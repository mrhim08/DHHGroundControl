#include "PlainSettingsBackendTest.h"

#include <QtCore/QFile>
#include <QtCore/QSettings>

#include "PlainSettingsBackend.h"

namespace {
const QString kName = QStringLiteral("claudeApiKey");
const QString kValue = QStringLiteral("test-key-123");
}  // namespace

void PlainSettingsBackendTest::init()
{
    UnitTest::init();
    QVERIFY(_dir.isValid());
    _iniPath = _dir.filePath(QStringLiteral("settings.ini"));
    QFile::remove(_iniPath);
    _settings = std::make_unique<QSettings>(_iniPath, QSettings::IniFormat);
}

void PlainSettingsBackendTest::cleanup()
{
    _settings.reset();
    UnitTest::cleanup();
}

void PlainSettingsBackendTest::_writeReadRemoveRoundTrip()
{
    PlainSettingsBackend backend(_settings.get());
    QVERIFY(backend.isAvailable());

    QCOMPARE(backend.write(kName, kValue), SecretResult::Ok);
    QString value;
    QCOMPARE(backend.read(kName, value), SecretResult::Ok);
    QCOMPARE(value, kValue);

    QCOMPARE(backend.remove(kName), SecretResult::Ok);
    QString after;
    QCOMPARE(backend.read(kName, after), SecretResult::NotFound);
    QCOMPARE(backend.remove(kName), SecretResult::NotFound);
}

void PlainSettingsBackendTest::_missingKeyIsNotFound()
{
    PlainSettingsBackend backend(_settings.get());
    QString value = QStringLiteral("untouched");

    QCOMPARE(backend.read(QStringLiteral("groqApiKey"), value), SecretResult::NotFound);
}

void PlainSettingsBackendTest::_usesAiGroupOfTheSettingsFile()
{
    PlainSettingsBackend backend(_settings.get());

    QCOMPARE(backend.write(kName, kValue), SecretResult::Ok);

    // A fresh QSettings on the same file proves it reached the disk under the AI group
    QSettings reopened(_iniPath, QSettings::IniFormat);
    QCOMPARE(reopened.value(QStringLiteral("AI/claudeApiKey")).toString(), kValue);
    QCOMPARE(reopened.allKeys(), QStringList{QStringLiteral("AI/claudeApiKey")});
}

void PlainSettingsBackendTest::_reportsSettingsFileStore()
{
    PlainSettingsBackend backend(_settings.get());

    QCOMPARE(backend.kind(), QStringLiteral("settings-file"));
    QVERIFY(backend.storesInSettingsFile());
}

UT_REGISTER_TEST(PlainSettingsBackendTest, TestLabel::Unit)
