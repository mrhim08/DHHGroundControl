#include "FlyViewSettingsTest.h"

#include <QtCore/QRegularExpression>
#include <QtCore/QScopeGuard>

#include "FlyViewSettings.h"
#include "SettingsManager.h"
#include "VideoSettings.h"

void FlyViewSettingsTest::_defaults()
{
    FlyViewSettings* const settings = SettingsManager::instance()->flyViewSettings();
    QVERIFY(settings);

    // Preview feature and its debug chrome must be off by default
    Fact* const useGeoMapEngine = settings->useGeoMapEngine();
    QVERIFY(useGeoMapEngine);
    QCOMPARE(useGeoMapEngine->rawValue().toBool(), false);
    Fact* const geoMapDebugUI = settings->geoMapDebugUI();
    QVERIFY(geoMapDebugUI);
    QCOMPARE(geoMapDebugUI->rawValue().toBool(), false);

    // Force arm bypasses pre-arm checks; it must be opt-in
    Fact* const allowForceArm = settings->allowForceArm();
    QVERIFY(allowForceArm);
    QCOMPARE(allowForceArm->rawValue().toBool(), false);
    QVERIFY(settings->userVisible());
}

void FlyViewSettingsTest::_useGeoMapEngineToggle()
{
    FlyViewSettings* const settings = SettingsManager::instance()->flyViewSettings();
    QVERIFY(settings);

    Fact* const useGeoMapEngine = settings->useGeoMapEngine();
    QVERIFY(useGeoMapEngine);
    const QVariant saved = useGeoMapEngine->rawValue();
    const auto guard = qScopeGuard([useGeoMapEngine, saved] { useGeoMapEngine->setRawValue(saved); });

    ignoreLogMessage("API.QGCApplication.AppMessage", QtDebugMsg,
                     QRegularExpression(QStringLiteral("Restart application for changes to take effect")));
    useGeoMapEngine->setRawValue(true);
    QCOMPARE(useGeoMapEngine->rawValue().toBool(), true);
    useGeoMapEngine->setRawValue(false);
    QCOMPARE(useGeoMapEngine->rawValue().toBool(), false);
}

void FlyViewSettingsTest::_hudInstrumentNamedDhh()
{
    Fact* const fact = SettingsManager::instance()->flyViewSettings()->instrumentQmlFile2();
    QVERIFY(fact);

    const QStringList strings = fact->enumStrings();
    QVERIFY2(strings.contains(QStringLiteral("DHH HUD")), qPrintable(strings.join(QLatin1Char(','))));
    for (const QString& s : strings) {
        QVERIFY2(!s.contains(QStringLiteral("Titan")), qPrintable(s));
    }

    // The stored value is unchanged, so saved settings keep working
    const int index = fact->enumValues().indexOf(QStringLiteral("qrc:/qml/QGroundControl/TitanHud/TitanHudInstrument.qml"));
    QVERIFY(index >= 0);
    QVERIFY(index < strings.count());
    QCOMPARE(strings.at(index), QStringLiteral("DHH HUD"));
}

void FlyViewSettingsTest::_hudOverlayDescriptionNamedDhh()
{
    Fact* const fact = SettingsManager::instance()->videoSettings()->hudOverlay();
    QVERIFY(fact);

    const QString desc = fact->shortDescription();
    QVERIFY2(desc.contains(QStringLiteral("DHH HUD")), qPrintable(desc));
    QVERIFY2(!desc.contains(QStringLiteral("Titan")), qPrintable(desc));
}

UT_REGISTER_TEST(FlyViewSettingsTest, TestLabel::Unit)
