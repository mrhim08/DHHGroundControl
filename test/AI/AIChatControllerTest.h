#pragma once

#include "BaseClasses/VehicleTest.h"

class AIChatController;

/// Proves whether Titan AI can put control traffic on the link. Contract under the read-only lock:
/// no action outside {get_parameter, wait, async_wait} reaches the vehicle.
///
/// Permutations run in a loop inside one test method: every method costs a full MockLink connect
/// (about 5 s), and per-row methods exceed the Integration CTest timeout (120 s).
class AIChatControllerTest : public VehicleTest
{
    Q_OBJECT

public:
    AIChatControllerTest();

protected slots:
    void init() override;
    void cleanup() override;

private slots:
    void _vehicleApiPositiveControl();
    void _readOnlyPropertyIsTrue();
    void _processAIResponseDropsActions();
    void _executeCommandSendsNothing();
    void _executeVehicleCommandRejectsControl();
    void _getParameterStillAllowed();

private:
    void _clearCounts();
    /// Sends a harmless marker command and waits until MockLink has received it.
    void _sendSentinelAndWait();
    /// Names of every control-traffic counter that is above zero, plus a changed target parameter.
    QStringList _controlTraffic() const;
    QByteArray _anthropicReply(const QJsonObject& aiJson) const;
    QVariantMap _action(const QString& name, const QVariantMap& parameters = QVariantMap()) const;

    AIChatController* _ai = nullptr;
    bool _savedConfirmDangerous = true;
    QVariant _paramBaseline;
};
