#include "SecretMigrationTest.h"

#include <QtCore/QFile>
#include <QtCore/QSettings>

#include "FakeSecretBackend.h"
#include "PlainSettingsBackend.h"
#include "SecretMigration.h"

namespace {
const QString kGroup = QStringLiteral("AI");
const QString kName = QStringLiteral("claudeApiKey");
const QString kKey = QStringLiteral("AI/claudeApiKey");
const QString kValue = QStringLiteral("test-key-123");

/// True when the INI text on disk has a line for the last component of \a key. Reads the file itself: a second
/// QSettings on the same path shares the first one's unsynced in-memory state, so it cannot show what is on disk.
bool onDiskContains(const QString& path, const QString& key)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return false;
    }
    const QString prefix = key.section(QLatin1Char('/'), -1) + QLatin1Char('=');
    const QStringList lines = QString::fromUtf8(file.readAll()).split(QLatin1Char('\n'));
    for (const QString& line : lines) {
        if (line.trimmed().startsWith(prefix)) {
            return true;
        }
    }
    return false;
}
}  // namespace

void SecretMigrationTest::init()
{
    UnitTest::init();
    QVERIFY(_dir.isValid());
    _iniPath = _dir.filePath(QStringLiteral("settings.ini"));
    QFile::remove(_iniPath);
    _settings = std::make_unique<QSettings>(_iniPath, QSettings::IniFormat);
}

void SecretMigrationTest::cleanup()
{
    _settings.reset();
    // Put the file back so the temp directory can be deleted
    QFile::setPermissions(_iniPath, QFileDevice::ReadUser | QFileDevice::WriteUser);
    UnitTest::cleanup();
}

QString SecretMigrationTest::_iniValue(const QString& name) const
{
    QSettings reopened(_iniPath, QSettings::IniFormat);
    return reopened.value(kGroup + QLatin1Char('/') + name).toString();
}

void SecretMigrationTest::_successMovesValueAndPersistsRemoval()
{
    _settings->setValue(kKey, kValue);
    _settings->sync();
    FakeSecretBackend backend;

    QCOMPARE(migrateSecretFromSettings(*_settings, kGroup, kName, backend), MigrationState::Done);

    QCOMPARE(backend.values.value(kName), kValue);
    QVERIFY(!_settings->contains(kKey));
    // The removal must have reached the file, not only the in-memory QSettings
    QVERIFY(!onDiskContains(_iniPath, kKey));
}

void SecretMigrationTest::_failedWriteIsPendingAndKeepsSettingsValue()
{
    _settings->setValue(kKey, kValue);
    _settings->sync();
    FakeSecretBackend backend;
    backend.failWrite = true;

    QCOMPARE(migrateSecretFromSettings(*_settings, kGroup, kName, backend), MigrationState::Pending);

    QCOMPARE(_settings->value(kKey).toString(), kValue);
    QCOMPARE(_iniValue(kName), kValue);
}

void SecretMigrationTest::_corruptedReadBackIsPendingAndKeepsSettingsValue()
{
    _settings->setValue(kKey, kValue);
    _settings->sync();
    FakeSecretBackend backend;
    backend.corruptReadBack = true;

    QCOMPARE(migrateSecretFromSettings(*_settings, kGroup, kName, backend), MigrationState::Pending);

    QCOMPARE(_settings->value(kKey).toString(), kValue);
    QCOMPARE(_iniValue(kName), kValue);
    QVERIFY2(!backend.values.contains(kName), "the value written for the failed read-back was left in the store");
}

void SecretMigrationTest::_failedReadBackIsPendingAndKeepsSettingsValue()
{
    _settings->setValue(kKey, kValue);
    _settings->sync();
    FakeSecretBackend backend;
    backend.failRead = true;

    QCOMPARE(migrateSecretFromSettings(*_settings, kGroup, kName, backend), MigrationState::Pending);

    QCOMPARE(_settings->value(kKey).toString(), kValue);
    QCOMPARE(_iniValue(kName), kValue);
}

void SecretMigrationTest::_unavailableBackendIsPendingWithoutWriteAttempt()
{
    _settings->setValue(kKey, kValue);
    _settings->sync();
    FakeSecretBackend backend;
    backend.unavailable = true;

    QCOMPARE(migrateSecretFromSettings(*_settings, kGroup, kName, backend), MigrationState::Pending);

    QCOMPARE(backend.writeCalls, 0);
    QCOMPARE(_settings->value(kKey).toString(), kValue);
    QCOMPARE(_iniValue(kName), kValue);
}

void SecretMigrationTest::_absentOrEmptySettingsValueIsNotNeeded_data()
{
    QTest::addColumn<bool>("keyPresent");

    QTest::newRow("key absent") << false;
    QTest::newRow("key present but empty string") << true;
}

void SecretMigrationTest::_absentOrEmptySettingsValueIsNotNeeded()
{
    QFETCH(bool, keyPresent);
    if (keyPresent) {
        _settings->setValue(kKey, QString());
        _settings->sync();
    }
    FakeSecretBackend backend;

    QCOMPARE(migrateSecretFromSettings(*_settings, kGroup, kName, backend), MigrationState::NotNeeded);

    QCOMPARE(backend.totalCalls(), 0);
    QVERIFY(backend.values.isEmpty());
}

void SecretMigrationTest::_existingBackendValueIsKeptAndSettingsCopyRemoved_data()
{
    QTest::addColumn<QString>("backendValue");

    QTest::newRow("different value") << QStringLiteral("test-newer-value");
    QTest::newRow("same value") << kValue;
}

void SecretMigrationTest::_existingBackendValueIsKeptAndSettingsCopyRemoved()
{
    // The store already has a value: the settings copy is the older one, so it is dropped and never written over it
    QFETCH(QString, backendValue);
    _settings->setValue(kKey, kValue);
    _settings->sync();
    FakeSecretBackend backend;
    backend.values.insert(kName, backendValue);

    QCOMPARE(migrateSecretFromSettings(*_settings, kGroup, kName, backend), MigrationState::Done);

    QCOMPARE(backend.writeCalls, 0);
    QCOMPARE(backend.values.value(kName), backendValue);
    QVERIFY(!_settings->contains(kKey));
    QVERIFY(!onDiskContains(_iniPath, kKey));
}

void SecretMigrationTest::_existingBackendValueWithFailedSettingsRemovalIsPendingAndUntouched()
{
    _settings->setValue(kKey, kValue);
    _settings->sync();
    QVERIFY(QFile::setPermissions(_iniPath, QFileDevice::ReadUser));
    FakeSecretBackend backend;
    const QString backendValue = QStringLiteral("test-newer-value");
    backend.values.insert(kName, backendValue);

    QCOMPARE(migrateSecretFromSettings(*_settings, kGroup, kName, backend), MigrationState::Pending);

    QCOMPARE(backend.writeCalls, 0);
    QCOMPARE(backend.values.value(kName), backendValue);
}

void SecretMigrationTest::_unreadableBackendIsPendingWithoutWriteAttempt()
{
    // Whether the store already has a value cannot be told, so nothing may be written over it
    _settings->setValue(kKey, kValue);
    _settings->sync();
    FakeSecretBackend backend;
    backend.values.insert(kName, QStringLiteral("test-newer-value"));
    backend.failRead = true;

    QCOMPARE(migrateSecretFromSettings(*_settings, kGroup, kName, backend), MigrationState::Pending);

    QCOMPARE(backend.writeCalls, 0);
    QCOMPARE(_settings->value(kKey).toString(), kValue);
    QCOMPARE(_iniValue(kName), kValue);
}

void SecretMigrationTest::_plainBackendKeepsKey()
{
    _settings->setValue(kKey, kValue);
    _settings->sync();
    PlainSettingsBackend backend(_settings.get());

    QCOMPARE(migrateSecretFromSettings(*_settings, kGroup, kName, backend), MigrationState::NotApplicable);

    QCOMPARE(_settings->value(kKey).toString(), kValue);
    QCOMPARE(_iniValue(kName), kValue);
}

void SecretMigrationTest::_otherKeysInGroupAreUntouched()
{
    _settings->setValue(kKey, kValue);
    _settings->setValue(QStringLiteral("AI/groqApiKey"), QStringLiteral("test-groq-456"));
    _settings->setValue(QStringLiteral("AI/model"), QStringLiteral("test-model"));
    _settings->setValue(QStringLiteral("Other/claudeApiKey"), QStringLiteral("test-other"));
    _settings->sync();
    FakeSecretBackend backend;

    QCOMPARE(migrateSecretFromSettings(*_settings, kGroup, kName, backend), MigrationState::Done);

    QCOMPARE(_iniValue(QStringLiteral("groqApiKey")), QStringLiteral("test-groq-456"));
    QCOMPARE(_iniValue(QStringLiteral("model")), QStringLiteral("test-model"));
    QCOMPARE(QSettings(_iniPath, QSettings::IniFormat).value(QStringLiteral("Other/claudeApiKey")).toString(),
             QStringLiteral("test-other"));
    QCOMPARE(backend.values.size(), 1);
    QVERIFY(!backend.values.contains(QStringLiteral("groqApiKey")));
}

void SecretMigrationTest::_unusualValuesRoundTripExactly_data()
{
    QTest::addColumn<QString>("value");

    QTest::newRow("spaces inside") << QStringLiteral("test key with spaces");
    QTest::newRow("equals signs") << QStringLiteral("test=key==value=");
    QTest::newRow("unicode") << QString::fromUtf8(
        "test-kh\xC3\xB3"
        "a-\xE2\x82\xAC-\xE6\xBC\xA2\xE5\xAD\x97");
    QTest::newRow("200+ chars") << (QStringLiteral("test-") + QString(230, QLatin1Char('x')));
    QTest::newRow("semicolon and quotes") << QStringLiteral("test;\"key\",'a'#b");
}

void SecretMigrationTest::_unusualValuesRoundTripExactly()
{
    QFETCH(QString, value);
    _settings->setValue(kKey, value);
    _settings->sync();
    // What the file really hands back must be the value itself, otherwise the check below proves nothing
    QCOMPARE(_iniValue(kName), value);
    FakeSecretBackend backend;

    QCOMPARE(migrateSecretFromSettings(*_settings, kGroup, kName, backend), MigrationState::Done);

    QCOMPARE(backend.values.value(kName), value);
}

void SecretMigrationTest::_readOnlyIniMakesSettingsRemovalFail()
{
    // Precondition of the next test: a read-only INI really makes QSettings removal fail on this platform
    _settings->setValue(kKey, kValue);
    _settings->sync();
    QVERIFY(QFile::setPermissions(_iniPath, QFileDevice::ReadUser));

    _settings->remove(kKey);
    _settings->sync();

    QVERIFY(_settings->status() != QSettings::NoError);
    QVERIFY(onDiskContains(_iniPath, kKey));
}

void SecretMigrationTest::_failedSettingsRemovalAfterVerifiedCopyIsPendingWithoutLoss()
{
    _settings->setValue(kKey, kValue);
    _settings->sync();
    QVERIFY(QFile::setPermissions(_iniPath, QFileDevice::ReadUser));
    FakeSecretBackend backend;

    QCOMPARE(migrateSecretFromSettings(*_settings, kGroup, kName, backend), MigrationState::Pending);

    // No loss: the value is still on disk in the INI or held by the backend
    QVERIFY(onDiskContains(_iniPath, kKey) || backend.values.value(kName) == kValue);
}

UT_REGISTER_TEST(SecretMigrationTest, TestLabel::Unit)
