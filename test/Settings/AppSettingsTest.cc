#include "AppSettingsTest.h"

#include "AppSettings.h"
#include "FirmwarePluginManager.h"
#include "QGCMAVLink.h"
#include "QGroundControlQmlGlobal.h"
#include "SettingsManager.h"
#include "qgc_version.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QFileInfo>
#include <QtCore/QSettings>
#include <QtGui/QGuiApplication>

UT_REGISTER_TEST(AppSettingsTest, TestLabel::Unit)

void AppSettingsTest::_preferredFirmwareClassEnumFiltered()
{
    _verifyFirmwareClassEnumFiltered(SettingsManager::instance()->appSettings()->preferredFirmwareClass());
}

void AppSettingsTest::_offlineEditingFirmwareClassEnumFiltered()
{
    _verifyFirmwareClassEnumFiltered(SettingsManager::instance()->appSettings()->offlineEditingFirmwareClass());
}

void AppSettingsTest::_displayNameHasNoDailySuffix()
{
    const QString displayName = QGuiApplication::applicationDisplayName();
    QCOMPARE(displayName, QStringLiteral(QGC_APP_NAME));
    QVERIFY2(!displayName.contains(QStringLiteral("Daily"), Qt::CaseInsensitive), qPrintable(displayName));
}

void AppSettingsTest::_appNameQmlMatchesDisplayName()
{
    QCOMPARE(QGroundControlQmlGlobal::appName(), QStringLiteral(QGC_APP_NAME));
}

void AppSettingsTest::_storageNameStaysApplicationName()
{
    const QString applicationName = QCoreApplication::applicationName();
    QVERIFY(applicationName != QStringLiteral(QGC_APP_NAME));
    QVERIFY(applicationName.startsWith(QStringLiteral(QGC_APP_NAME)));

    // QSettings file and default save path are both derived from applicationName, not the display name
    const QSettings settings;
    QCOMPARE(QFileInfo(settings.fileName()).completeBaseName(), applicationName);

    const QString savePath = SettingsManager::instance()->appSettings()->savePath()->rawValue().toString();
    QVERIFY2(savePath.endsWith(applicationName), qPrintable(savePath));
}

void AppSettingsTest::_verifyFirmwareClassEnumFiltered(Fact *fact)
{
    const QList<QGCMAVLink::FirmwareClass_t> supportedClasses = FirmwarePluginManager::instance()->supportedFirmwareClasses();

    const QVariantList enumValues = fact->enumValues();
    QCOMPARE(fact->enumStrings().count(), enumValues.count());
    QVERIFY(!enumValues.isEmpty());

    for (const QVariant &enumValue : enumValues) {
        const auto firmwareClass = static_cast<QGCMAVLink::FirmwareClass_t>(enumValue.toUInt());
        QVERIFY2(supportedClasses.contains(firmwareClass),
                 qPrintable(QStringLiteral("%1 enum offers unsupported firmware class %2").arg(fact->name()).arg(enumValue.toUInt())));
    }

    QVERIFY2(supportedClasses.contains(static_cast<QGCMAVLink::FirmwareClass_t>(fact->rawValue().toUInt())),
             qPrintable(QStringLiteral("%1 value is an unsupported firmware class %2").arg(fact->name()).arg(fact->rawValue().toUInt())));
}
