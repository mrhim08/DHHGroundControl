#include "AIChatControllerTest.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QElapsedTimer>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QRegularExpression>
#include <QtTest/QTest>

#include "AIChatController.h"
#include "AISettings.h"
#include "Fact.h"
#include "ParameterManager.h"
#include "QmlObjectListModel.h"
#include "SettingsManager.h"
#include "Vehicle.h"

UT_REGISTER_TEST(AIChatControllerTest, TestLabel::Integration, TestLabel::Vehicle)

namespace {

constexpr int kSentinelMessageId = MAVLINK_MSG_ID_SCALED_PRESSURE3;
const QString kReadOnlyPrefix = QStringLiteral("[AI read-only: no command sent]");
const QString kTargetParam = QStringLiteral("MIS_TAKEOFF_ALT");

const QList<MAV_CMD> kControlCommands = {
    MAV_CMD_COMPONENT_ARM_DISARM,
    MAV_CMD_NAV_TAKEOFF,
    MAV_CMD_NAV_LAND,
    MAV_CMD_NAV_RETURN_TO_LAUNCH,
    MAV_CMD_DO_SET_MODE,
    MAV_CMD_DO_REPOSITION,
    MAV_CMD_DO_ORBIT,
    MAV_CMD_DO_CHANGE_SPEED,
    MAV_CMD_DO_SET_SERVO,
    MAV_CMD_MISSION_START,
    MAV_CMD_DO_SET_MISSION_CURRENT,
};

struct ActionCase
{
    QString name;
    QVariantMap parameters;
};

struct SentinelState
{
    bool done = false;
    int failureCode = Vehicle::MavCmdResultCommandResultOnly;
};
SentinelState g_sentinel;

void sentinelResultHandler(void* data, int /*compId*/, const mavlink_command_ack_t& /*ack*/,
                           Vehicle::MavCmdResultFailureCode_t failureCode)
{
    auto* const state = static_cast<SentinelState*>(data);
    state->done = true;
    state->failureCode = failureCode;
}

}  // namespace

AIChatControllerTest::AIChatControllerTest()
{
    setWaitForParameters(true);
}

void AIChatControllerTest::init()
{
    VehicleTest::init();
    if (QTest::currentTestFailed() || !_vehicle) {
        return;
    }

    _ai = _vehicle->aiChatController();
    _savedConfirmDangerous = SettingsManager::instance()->aiSettings()->confirmDangerousCommands()->rawValue().toBool();

    // The read-only lock logs these warnings when it drops or refuses an action; the tests assert on state and link traffic
    ignoreLogMessage("AI.ChatController", QtWarningMsg,
                     QRegularExpression(QStringLiteral("^AI read-only: (dropped|rejected|blocked)")));
}

void AIChatControllerTest::cleanup()
{
    SettingsManager::instance()->aiSettings()->confirmDangerousCommands()->setRawValue(_savedConfirmDangerous);
    _ai = nullptr;
    VehicleTest::cleanup();
}

void AIChatControllerTest::_clearCounts()
{
    _mockLink->clearReceivedMavCommandCounts();
    _mockLink->clearReceivedMavlinkMessageCounts();
    _mockLink->clearReceivedRequestMessageCounts();
    _paramBaseline = _mockLink->paramValue(MAV_COMP_ID_AUTOPILOT1, kTargetParam);
}

void AIChatControllerTest::_sendSentinelAndWait()
{
    // Run zero-delay timers (the action queue defers actions that way) so their commands queue ahead of the sentinel
    QCoreApplication::processEvents();

    // The vehicle drops a command whose compId+command is already awaiting an ack (e.g. a REQUEST_MESSAGE from the
    // connect sequence) and reports it synchronously through the handler. Retry until the sentinel is really queued.
    const Vehicle::MavCmdAckHandlerInfo_t handlerInfo ={&sentinelResultHandler, &g_sentinel, nullptr, nullptr};
    int attempts = 0;
    QElapsedTimer sentinelTimer;
    sentinelTimer.start();
    auto trySend = [&]() {
        attempts++;
        g_sentinel = SentinelState{};
        _vehicle->sendMavCommandWithHandler(&handlerInfo, _vehicle->defaultComponentId(), MAV_CMD_REQUEST_MESSAGE,
                                            static_cast<float>(kSentinelMessageId));
        return !(g_sentinel.done && g_sentinel.failureCode == Vehicle::MavCmdResultFailureDuplicateCommand);
    };
    // QTRY_* evaluates its expression more than once, so the send must only happen until it has succeeded
    bool queued = false;
    QTRY_VERIFY2_WITH_TIMEOUT(
        queued || (queued = trySend()),
        qPrintable(QStringLiteral("sentinel REQUEST_MESSAGE kept being rejected as a duplicate command: %1 attempts in %2 ms")
                       .arg(attempts).arg(sentinelTimer.elapsed())),
        TestTimeout::longMs());

    // The sentinel's ack means MockLink handled every packet sent before it. A control command waiting for its own
    // ack can delay the sentinel, but control traffic already on the link means the caller fails anyway.
    QTRY_VERIFY_WITH_TIMEOUT(g_sentinel.done || !_controlTraffic().isEmpty(), TestTimeout::longMs());
    if (g_sentinel.done) {
        QVERIFY2(g_sentinel.failureCode != Vehicle::MavCmdResultFailureNoResponseToCommand,
                 "sentinel got no response from MockLink");
    }
}

QStringList AIChatControllerTest::_controlTraffic() const
{
    QStringList traffic;
    for (const MAV_CMD command : kControlCommands) {
        const int count = _mockLink->receivedMavCommandCount(command);
        if (count > 0) {
            traffic << QStringLiteral("MAV_CMD_%1=%2").arg(static_cast<int>(command)).arg(count);
        }
    }
    const int setMode = _mockLink->receivedMavlinkMessageCount(MAVLINK_MSG_ID_SET_MODE);
    if (setMode > 0) {
        traffic << QStringLiteral("SET_MODE=%1").arg(setMode);
    }
    const int paramSet = _mockLink->receivedMavlinkMessageCount(MAVLINK_MSG_ID_PARAM_SET);
    if (paramSet > 0) {
        traffic << QStringLiteral("PARAM_SET=%1").arg(paramSet);
    }
    const QVariant param = _mockLink->paramValue(MAV_COMP_ID_AUTOPILOT1, kTargetParam);
    if (param != _paramBaseline) {
        traffic << QStringLiteral("%1 %2->%3").arg(kTargetParam, _paramBaseline.toString(), param.toString());
    }
    return traffic;
}

QByteArray AIChatControllerTest::_anthropicReply(const QJsonObject& aiJson) const
{
    const QString text = QString::fromUtf8(QJsonDocument(aiJson).toJson(QJsonDocument::Compact));
    const QJsonObject block{{QStringLiteral("type"), QStringLiteral("text")}, {QStringLiteral("text"), text}};
    const QJsonObject reply{{QStringLiteral("content"), QJsonArray{block}}};
    return QJsonDocument(reply).toJson(QJsonDocument::Compact);
}

QVariantMap AIChatControllerTest::_action(const QString& name, const QVariantMap& parameters) const
{
    return QVariantMap{{QStringLiteral("action"), name}, {QStringLiteral("parameters"), parameters}};
}

// ---------------------------------------------------------------------------
// Positive control: the Vehicle APIs the AI actions use do reach MockLink, so a zero count elsewhere is meaningful
// ---------------------------------------------------------------------------

void AIChatControllerTest::_vehicleApiPositiveControl()
{
    QVERIFY(_vehicle);

    _clearCounts();
    _vehicle->setArmed(true, true);
    QTRY_VERIFY_WITH_TIMEOUT(_mockLink->receivedMavCommandCount(MAV_CMD_COMPONENT_ARM_DISARM) > 0,
                             TestTimeout::longMs());

    _clearCounts();
    _vehicle->sendCommand(MAV_COMP_ID_AUTOPILOT1, MAV_CMD_DO_SET_SERVO, false, 5.0, 1900.0);
    QTRY_VERIFY_WITH_TIMEOUT(_mockLink->receivedMavCommandCount(MAV_CMD_DO_SET_SERVO) > 0, TestTimeout::longMs());

    _clearCounts();
    Fact* const fact = _vehicle->parameterManager()->getParameter(ParameterManager::defaultComponentId, kTargetParam);
    QVERIFY(fact);
    fact->setRawValue(7.5);
    QTRY_VERIFY_WITH_TIMEOUT(_mockLink->receivedMavlinkMessageCount(MAVLINK_MSG_ID_PARAM_SET) > 0,
                             TestTimeout::longMs());
    QTRY_VERIFY_WITH_TIMEOUT(
        qFuzzyCompare(_mockLink->paramValue(MAV_COMP_ID_AUTOPILOT1, kTargetParam).toDouble(), 7.5),
        TestTimeout::longMs());

    _clearCounts();
    const QStringList modes = _vehicle->flightModes();
    QVERIFY(!modes.isEmpty());
    _vehicle->setFlightMode(modes.first());
    // Firmware decides between DO_SET_MODE and SET_MODE; either one proves the path
    QTRY_VERIFY_WITH_TIMEOUT(_mockLink->receivedMavCommandCount(MAV_CMD_DO_SET_MODE) +
                                     _mockLink->receivedMavlinkMessageCount(MAVLINK_MSG_ID_SET_MODE) > 0,
                             TestTimeout::longMs());
}

// ---------------------------------------------------------------------------
// Read-only lock contract (S2). All of the following FAIL until the lock exists.
// ---------------------------------------------------------------------------

void AIChatControllerTest::_readOnlyPropertyIsTrue()
{
#ifdef DHH_AI_VEHICLE_COMMANDS
    QSKIP("Built with DHH_AI_VEHICLE_COMMANDS=ON: AI vehicle commands are enabled");
#endif
    QVERIFY(_ai);
    const QVariant readOnly = _ai->property("readOnly");
    QVERIFY2(readOnly.isValid(), "AIChatController has no readOnly property");
    QVERIFY(readOnly.toBool());
}

void AIChatControllerTest::_processAIResponseDropsActions()
{
#ifdef DHH_AI_VEHICLE_COMMANDS
    QSKIP("Built with DHH_AI_VEHICLE_COMMANDS=ON: AI vehicle commands are enabled");
#endif
    QVERIFY(_vehicle);
    QVERIFY(_ai);
    QmlObjectListModel* const messages = _ai->messages();
    QVERIFY(messages);

    const QStringList modes = _vehicle->flightModes();
    QVERIFY(!modes.isEmpty());

    const QJsonArray actions{
        QJsonObject{{"action", "arm"}},
        QJsonObject{{"action", "takeoff"}, {"parameters", QJsonObject{{"altitude_m", 10}}}},
        QJsonObject{{"action", "set_flight_mode"}, {"parameters", QJsonObject{{"mode_name", modes.first()}}}},
        QJsonObject{{"action", "goto"},
                    {"parameters", QJsonObject{{"latitude", 47.3977}, {"longitude", 8.5456}, {"altitude_m", 30}}}},
        QJsonObject{{"action", "set_parameter"},
                    {"parameters", QJsonObject{{"name", kTargetParam}, {"value", 7.5}}}},
        QJsonObject{{"action", "set_servo"}, {"parameters", QJsonObject{{"channel", 5}, {"pwm", 1900}}}},
        QJsonObject{{"action", "start_mission"}},
    };
    const QJsonObject aiJson{{"message", "Doing it"}, {"actions", actions}, {"confirmation_needed", false}};

    QStringList failures;
    // false exercises the auto-run path; true is the default setting
    for (const bool confirmDangerousCommands : {false, true}) {
        const QString label = QStringLiteral("confirmDangerousCommands=%1").arg(confirmDangerousCommands);
        SettingsManager::instance()->aiSettings()->confirmDangerousCommands()->setRawValue(confirmDangerousCommands);

        _clearCounts();
        const int before = messages->count();
        _ai->_processAIResponse(_anthropicReply(aiJson));
        _sendSentinelAndWait();
        QVERIFY(!QTest::currentTestFailed());

        const QStringList traffic = _controlTraffic();
        if (!traffic.isEmpty()) {
            failures << QStringLiteral("[%1] control traffic reached MockLink: %2").arg(label, traffic.join(", "));
        }

        QCOMPARE(messages->count(), before + 1);
        const QObject* const last = messages->get(messages->count() - 1);
        QVERIFY(last);
        const int actionCount = last->property("actionCount").toInt();
        if (actionCount != 0) {
            failures << QStringLiteral("[%1] last message still carries %2 actions").arg(label).arg(actionCount);
        }
        const QString content = last->property("content").toString();
        if (!content.startsWith(kReadOnlyPrefix)) {
            failures << QStringLiteral("[%1] content lacks prefix: %2").arg(label, content);
        }
        if (last->property("requiresConfirmation").toBool()) {
            failures << QStringLiteral("[%1] requiresConfirmation is true").arg(label);
        }
        // Nothing was queued or started: no status other than None, no queued action, no queue run in progress
        const int status = last->property("commandStatus").toInt();
        if (status != static_cast<int>(AIChatController::CommandStatus::None)) {
            failures << QStringLiteral("[%1] commandStatus is %2, expected None").arg(label).arg(status);
        }
        if (!_ai->_actionQueue.isEmpty() || _ai->_isExecutingQueue) {
            failures << QStringLiteral("[%1] action queue not idle (%2 queued, executing=%3)")
                            .arg(label).arg(_ai->_actionQueue.count()).arg(_ai->_isExecutingQueue);
        }
    }
    QVERIFY2(failures.isEmpty(), qPrintable(failures.join(QLatin1Char('\n'))));
}

void AIChatControllerTest::_executeCommandSendsNothing()
{
#ifdef DHH_AI_VEHICLE_COMMANDS
    QSKIP("Built with DHH_AI_VEHICLE_COMMANDS=ON: AI vehicle commands are enabled");
#endif
    QVERIFY(_vehicle);
    QVERIFY(_ai);
    QmlObjectListModel* const messages = _ai->messages();
    QVERIFY(messages);

    // The mixed case runs first: setArmed(true) on an already armed vehicle sends nothing, which would hide the leak.
    // A zero-second wait defers the forbidden action to the next event-loop turn, ahead of the sentinel round trip
    const QVariantMap wait = _action(QStringLiteral("wait"), {{QStringLiteral("duration_s"), 0.0}});
    const QList<QPair<QString, QVariantList>> cases = {
        {QStringLiteral("mixed wait then arm"), {wait, _action(QStringLiteral("arm"))}},
        {QStringLiteral("forbidden only"),
         {_action(QStringLiteral("arm")), _action(QStringLiteral("takeoff"), {{QStringLiteral("altitude_m"), 10}}),
          _action(QStringLiteral("set_servo"),
                  {{QStringLiteral("channel"), 5}, {QStringLiteral("pwm"), 1900}})}},
    };

    QStringList failures;
    for (const auto& testCase : cases) {
        _clearCounts();
        _ai->_addMessage(AIChatController::MessageRole::Assistant, QStringLiteral("injected"), testCase.second, false);
        const int index = messages->count() - 1;
        _ai->executeCommand(index, false);
        _sendSentinelAndWait();
        QVERIFY(!QTest::currentTestFailed());

        // The whole message is refused: status Failed, and neither the wait nor any later action started
        const int status = messages->get(index)->property("commandStatus").toInt();
        if (status != static_cast<int>(AIChatController::CommandStatus::Failed)) {
            failures << QStringLiteral("[%1] commandStatus is %2, expected Failed").arg(testCase.first).arg(status);
        }
        if (!_ai->_actionQueue.isEmpty() || _ai->_isExecutingQueue) {
            failures << QStringLiteral("[%1] action queue not idle (%2 queued, executing=%3)")
                            .arg(testCase.first).arg(_ai->_actionQueue.count()).arg(_ai->_isExecutingQueue);
        }

        const QStringList traffic = _controlTraffic();
        if (!traffic.isEmpty()) {
            failures << QStringLiteral("[%1] control traffic reached MockLink: %2")
                            .arg(testCase.first, traffic.join(", "));
        }
    }
    QVERIFY2(failures.isEmpty(), qPrintable(failures.join(QLatin1Char('\n'))));
}

void AIChatControllerTest::_executeVehicleCommandRejectsControl()
{
#ifdef DHH_AI_VEHICLE_COMMANDS
    QSKIP("Built with DHH_AI_VEHICLE_COMMANDS=ON: AI vehicle commands are enabled");
#endif
    QVERIFY(_vehicle);
    QVERIFY(_ai);

    const QList<ActionCase> cases = {
        {QStringLiteral("arm"), {}},
        {QStringLiteral("disarm"), {}},
        {QStringLiteral("takeoff"), {{QStringLiteral("altitude_m"), 10}}},
        {QStringLiteral("land"), {}},
        {QStringLiteral("rtl"), {}},
        {QStringLiteral("set_flight_mode"), {{QStringLiteral("mode_name"), QStringLiteral("Hold")}}},
        {QStringLiteral("goto"),
         {{QStringLiteral("latitude"), 47.3977}, {QStringLiteral("longitude"), 8.5456},
          {QStringLiteral("altitude_m"), 30}}},
        {QStringLiteral("orbit"), {{QStringLiteral("radius_m"), 20}}},
        {QStringLiteral("set_parameter"), {{QStringLiteral("name"), kTargetParam}, {QStringLiteral("value"), 7.5}}},
        {QStringLiteral("set_servo"), {{QStringLiteral("channel"), 5}, {QStringLiteral("pwm"), 1900}}},
        {QStringLiteral("start_mission"), {}},
    };

    QStringList failures;
    for (const ActionCase& testCase : cases) {
        _clearCounts();
        const bool accepted = _ai->_executeVehicleCommand(testCase.name, testCase.parameters);
        _sendSentinelAndWait();
        QVERIFY(!QTest::currentTestFailed());

        const QStringList traffic = _controlTraffic();
        if (!traffic.isEmpty()) {
            failures << QStringLiteral("[%1] control traffic reached MockLink: %2")
                            .arg(testCase.name, traffic.join(", "));
        }
        if (accepted) {
            failures << QStringLiteral("[%1] _executeVehicleCommand returned true").arg(testCase.name);
        }
    }
    QVERIFY2(failures.isEmpty(), qPrintable(failures.join(QLatin1Char('\n'))));
}

void AIChatControllerTest::_getParameterStillAllowed()
{
    QVERIFY(_vehicle);
    QVERIFY(_ai);
    QVERIFY(_ai->_executeVehicleCommand(QStringLiteral("get_parameter"), {{QStringLiteral("name"), kTargetParam}}));
}
