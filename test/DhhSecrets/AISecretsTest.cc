#include "AISecretsTest.h"

#include <QtCore/QFile>
#include <QtCore/QMetaMethod>
#include <QtCore/QMetaObject>
#include <QtCore/QMetaProperty>
#include <QtCore/QSettings>
#include <QtTest/QSignalSpy>

#include "AISecrets.h"
#include "FakeSecretBackend.h"
#include "PlainSettingsBackend.h"
#include "SecretBackendFactory.h"

namespace {
const QString kClaudeIni = QStringLiteral("AI/claudeApiKey");
const QString kGroqIni = QStringLiteral("AI/groqApiKey");
const QString kClaudeName = QStringLiteral("claudeApiKey");
const QString kGroqName = QStringLiteral("groqApiKey");
const QString kClaude = QStringLiteral("test-claude-key-123");
const QString kGroq = QStringLiteral("test-groq-key-456");
}  // namespace

void AISecretsTest::init()
{
    UnitTest::init();
    QVERIFY(_dir.isValid());
    _iniPath = _dir.filePath(QStringLiteral("settings.ini"));
    QFile::remove(_iniPath);
    _settings = std::make_unique<QSettings>(_iniPath, QSettings::IniFormat);
}

void AISecretsTest::cleanup()
{
    _settings.reset();
    // Put the file back so the temp directory can be deleted
    QFile::setPermissions(_iniPath, QFileDevice::ReadUser | QFileDevice::WriteUser);
    UnitTest::cleanup();
}

std::unique_ptr<AISecrets> AISecretsTest::_make(std::unique_ptr<FakeSecretBackend> fake)
{
    return std::make_unique<AISecrets>(std::move(fake), _settings.get());
}

bool AISecretsTest::_iniContains(const QString& key) const
{
    // Reads the file itself: a second QSettings on the same path shares the first one's unsynced in-memory state
    QFile file(_iniPath);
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

QString AISecretsTest::_iniValue(const QString& key) const
{
    QSettings reopened(_iniPath, QSettings::IniFormat);
    return reopened.value(key).toString();
}

void AISecretsTest::_constructionMigratesBothKeysOutOfTheIni()
{
    _settings->setValue(kClaudeIni, kClaude);
    _settings->setValue(kGroqIni, kGroq);
    _settings->sync();
    auto fake = std::make_unique<FakeSecretBackend>();
    FakeSecretBackend* backend = fake.get();

    const auto secrets = _make(std::move(fake));

    QCOMPARE(secrets->claudeKey(), kClaude);
    QCOMPARE(secrets->groqKey(), kGroq);
    QVERIFY(secrets->hasClaudeKey());
    QVERIFY(secrets->hasGroqKey());
    QVERIFY(!secrets->migrationPending());
    QCOMPARE(backend->values.value(kClaudeName), kClaude);
    QCOMPARE(backend->values.value(kGroqName), kGroq);
    QVERIFY(!_iniContains(kClaudeIni));
    QVERIFY(!_iniContains(kGroqIni));
}

void AISecretsTest::_constructionWithFailingBackendKeepsIniKeysUsable_data()
{
    QTest::addColumn<bool>("unavailable");
    QTest::addColumn<bool>("failWrite");
    QTest::addColumn<bool>("corruptReadBack");

    QTest::newRow("store unavailable") << true << false << false;
    QTest::newRow("write fails") << false << true << false;
    QTest::newRow("read-back differs") << false << false << true;
}

void AISecretsTest::_constructionWithFailingBackendKeepsIniKeysUsable()
{
    QFETCH(bool, unavailable);
    QFETCH(bool, failWrite);
    QFETCH(bool, corruptReadBack);
    _settings->setValue(kClaudeIni, kClaude);
    _settings->setValue(kGroqIni, kGroq);
    _settings->sync();
    auto fake = std::make_unique<FakeSecretBackend>();
    fake->unavailable = unavailable;
    fake->failWrite = failWrite;
    fake->corruptReadBack = corruptReadBack;

    const auto secrets = _make(std::move(fake));

    QCOMPARE(_iniValue(kClaudeIni), kClaude);
    QCOMPARE(_iniValue(kGroqIni), kGroq);
    QVERIFY(secrets->migrationPending());
    // The user must not lose a working key because the store failed
    QCOMPARE(secrets->claudeKey(), kClaude);
    QCOMPARE(secrets->groqKey(), kGroq);
    // Choice: a key that is still usable counts as set
    QVERIFY(secrets->hasClaudeKey());
    QVERIFY(secrets->hasGroqKey());
}

void AISecretsTest::_constructionWithNoKeysIsEmptyAndNotPending()
{
    auto fake = std::make_unique<FakeSecretBackend>();
    FakeSecretBackend* backend = fake.get();

    const auto secrets = _make(std::move(fake));

    QVERIFY(!secrets->hasClaudeKey());
    QVERIFY(!secrets->hasGroqKey());
    QVERIFY(!secrets->migrationPending());
    QCOMPARE(secrets->claudeKey(), QString());
    QCOMPARE(secrets->groqKey(), QString());
    QCOMPARE(backend->writeCalls, 0);
}

void AISecretsTest::_setClaudeKeyStoresInBackendEmitsOnceAndWritesNothingToIni()
{
    auto fake = std::make_unique<FakeSecretBackend>();
    FakeSecretBackend* backend = fake.get();
    const auto secrets = _make(std::move(fake));
    QSignalSpy claudeSpy(secrets.get(), &AISecrets::claudeKeyChanged);
    QSignalSpy groqSpy(secrets.get(), &AISecrets::groqKeyChanged);

    QVERIFY(secrets->setClaudeKey(kClaude));

    QCOMPARE(backend->values.value(kClaudeName), kClaude);
    QCOMPARE(claudeSpy.count(), 1);
    QCOMPARE(groqSpy.count(), 0);
    QVERIFY(secrets->hasClaudeKey());
    QCOMPARE(secrets->claudeKey(), kClaude);
    QVERIFY(!_iniContains(kClaudeIni));
    QVERIFY(QSettings(_iniPath, QSettings::IniFormat).allKeys().isEmpty());
}

void AISecretsTest::_setClaudeKeyRefusedByBackendReturnsFalseAndChangesNothing()
{
    auto fake = std::make_unique<FakeSecretBackend>();
    FakeSecretBackend* backend = fake.get();
    const auto secrets = _make(std::move(fake));
    QVERIFY(secrets->setClaudeKey(kClaude));
    backend->failWrite = true;
    QSignalSpy claudeSpy(secrets.get(), &AISecrets::claudeKeyChanged);

    QVERIFY(!secrets->setClaudeKey(QStringLiteral("test-claude-key-other")));

    QCOMPARE(claudeSpy.count(), 0);
    QVERIFY(secrets->hasClaudeKey());
    QCOMPARE(secrets->claudeKey(), kClaude);
    QCOMPARE(backend->values.value(kClaudeName), kClaude);
    QVERIFY(!_iniContains(kClaudeIni));
}

void AISecretsTest::_clearClaudeKeyRemovesKeyAndEmitsOnce()
{
    auto fake = std::make_unique<FakeSecretBackend>();
    FakeSecretBackend* backend = fake.get();
    const auto secrets = _make(std::move(fake));
    QVERIFY(secrets->setClaudeKey(kClaude));
    QSignalSpy claudeSpy(secrets.get(), &AISecrets::claudeKeyChanged);

    QVERIFY(secrets->clearClaudeKey());

    QCOMPARE(claudeSpy.count(), 1);
    QVERIFY(!secrets->hasClaudeKey());
    QCOMPARE(secrets->claudeKey(), QString());
    QVERIFY(!backend->values.contains(kClaudeName));
}

void AISecretsTest::_setAndClearGroqKeyWorkAndNeverEmitClaudeSignal()
{
    auto fake = std::make_unique<FakeSecretBackend>();
    FakeSecretBackend* backend = fake.get();
    const auto secrets = _make(std::move(fake));
    QSignalSpy claudeSpy(secrets.get(), &AISecrets::claudeKeyChanged);
    QSignalSpy groqSpy(secrets.get(), &AISecrets::groqKeyChanged);

    QVERIFY(secrets->setGroqKey(kGroq));
    QCOMPARE(groqSpy.count(), 1);
    QVERIFY(secrets->hasGroqKey());
    QCOMPARE(secrets->groqKey(), kGroq);
    QCOMPARE(backend->values.value(kGroqName), kGroq);
    QVERIFY(!_iniContains(kGroqIni));

    backend->failWrite = true;
    QVERIFY(!secrets->setGroqKey(QStringLiteral("test-groq-key-other")));
    QCOMPARE(groqSpy.count(), 1);
    QCOMPARE(secrets->groqKey(), kGroq);
    backend->failWrite = false;

    QVERIFY(secrets->clearGroqKey());
    QCOMPARE(groqSpy.count(), 2);
    QVERIFY(!secrets->hasGroqKey());
    QCOMPARE(secrets->groqKey(), QString());
    QVERIFY(!backend->values.contains(kGroqName));

    QCOMPARE(claudeSpy.count(), 0);
    QVERIFY(!secrets->hasClaudeKey());
}

void AISecretsTest::_clearClaudeKeyNeverEmitsGroqSignal()
{
    const auto secrets = _make(std::make_unique<FakeSecretBackend>());
    QVERIFY(secrets->setClaudeKey(kClaude));
    QVERIFY(secrets->setGroqKey(kGroq));
    QSignalSpy groqSpy(secrets.get(), &AISecrets::groqKeyChanged);

    QVERIFY(secrets->clearClaudeKey());

    QCOMPARE(groqSpy.count(), 0);
    QVERIFY(secrets->hasGroqKey());
    QCOMPARE(secrets->groqKey(), kGroq);
}

void AISecretsTest::_setClaudeKeyWithEmptyStringBehavesAsClear()
{
    auto fake = std::make_unique<FakeSecretBackend>();
    FakeSecretBackend* backend = fake.get();
    const auto secrets = _make(std::move(fake));
    QVERIFY(secrets->setClaudeKey(kClaude));
    QSignalSpy claudeSpy(secrets.get(), &AISecrets::claudeKeyChanged);

    QVERIFY(secrets->setClaudeKey(QString()));

    QCOMPARE(claudeSpy.count(), 1);
    QVERIFY(!secrets->hasClaudeKey());
    QCOMPARE(secrets->claudeKey(), QString());
    QVERIFY(!backend->values.contains(kClaudeName));
}

void AISecretsTest::_setClaudeKeyTrimsLeadingAndTrailingWhitespace_data()
{
    QTest::addColumn<QString>("pasted");
    QTest::addColumn<QString>("expected");

    QTest::newRow("spaces both sides") << QStringLiteral("   test-claude-key-123   ")
                                       << QStringLiteral("test-claude-key-123");
    QTest::newRow("trailing newline") << QStringLiteral("test-claude-key-123\n")
                                      << QStringLiteral("test-claude-key-123");
    QTest::newRow("tab and CRLF") << QStringLiteral("\ttest-claude-key-123\r\n")
                                  << QStringLiteral("test-claude-key-123");
    QTest::newRow("inner space kept") << QStringLiteral(" test claude key ") << QStringLiteral("test claude key");
}

void AISecretsTest::_setClaudeKeyTrimsLeadingAndTrailingWhitespace()
{
    QFETCH(QString, pasted);
    QFETCH(QString, expected);
    auto fake = std::make_unique<FakeSecretBackend>();
    FakeSecretBackend* backend = fake.get();
    const auto secrets = _make(std::move(fake));

    QVERIFY(secrets->setClaudeKey(pasted));

    QCOMPARE(secrets->claudeKey(), expected);
    QCOMPARE(backend->values.value(kClaudeName), expected);
}

void AISecretsTest::_setGroqKeyTrimsWhitespaceAndEmptyBehavesAsClear()
{
    auto fake = std::make_unique<FakeSecretBackend>();
    FakeSecretBackend* backend = fake.get();
    const auto secrets = _make(std::move(fake));

    QVERIFY(secrets->setGroqKey(QStringLiteral("  test-groq-key-456 \n")));
    QCOMPARE(secrets->groqKey(), kGroq);
    QCOMPARE(backend->values.value(kGroqName), kGroq);

    // A key that is only whitespace is empty once trimmed, so it clears
    QVERIFY(secrets->setGroqKey(QStringLiteral("   \n")));
    QVERIFY(!secrets->hasGroqKey());
    QVERIFY(!backend->values.contains(kGroqName));
}

void AISecretsTest::_storeKindAndStoredInSettingsFileReflectTheBackend()
{
    {
        const auto secrets = _make(std::make_unique<FakeSecretBackend>());
        QCOMPARE(secrets->storeKind(), QStringLiteral("fake"));
        QVERIFY(!secrets->storedInSettingsFile());
    }
    {
        auto fake = std::make_unique<FakeSecretBackend>();
        fake->storesInSettingsFileFlag = true;
        const auto secrets = _make(std::move(fake));
        QCOMPARE(secrets->storeKind(), QStringLiteral("fake"));
        QVERIFY(secrets->storedInSettingsFile());
    }
}

void AISecretsTest::_qmlCannotReadAKey()
{
    const QMetaObject& mo = AISecrets::staticMetaObject;
    const QStringList forbidden{QStringLiteral("claudeKey"), QStringLiteral("groqKey")};
    // Properties of string type that QML may read: the object name and the store kind, never a key
    const QStringList allowedStringProperties{QStringLiteral("objectName"), QStringLiteral("storeKind")};

    for (int i = 0; i < mo.propertyCount(); ++i) {
        const QMetaProperty property = mo.property(i);
        const QString name = QString::fromLatin1(property.name());
        QVERIFY2(!forbidden.contains(name), qPrintable(QStringLiteral("QML-visible property ") + name));
        if (property.metaType().id() == QMetaType::QString || property.metaType().id() == QMetaType::QVariant) {
            QVERIFY2(allowedStringProperties.contains(name),
                     qPrintable(QStringLiteral("QML-visible string property ") + name));
        }
    }

    for (int i = 0; i < mo.methodCount(); ++i) {
        const QMetaMethod method = mo.method(i);
        if (method.methodType() != QMetaMethod::Method && method.methodType() != QMetaMethod::Slot) {
            continue;
        }
        const QString name = QString::fromLatin1(method.name());
        QVERIFY2(!forbidden.contains(name), qPrintable(QStringLiteral("QML-visible method ") + name));
        const int returnType = method.returnMetaType().id();
        QVERIFY2(returnType != QMetaType::QString && returnType != QMetaType::QVariant,
                 qPrintable(QStringLiteral("QML-visible method returning a string: ") + name));
    }

    const QStringList invokables{QStringLiteral("setClaudeKey(QString)"), QStringLiteral("clearClaudeKey()"),
                                 QStringLiteral("setGroqKey(QString)"), QStringLiteral("clearGroqKey()")};
    for (const QString& signature : invokables) {
        const int index = mo.indexOfMethod(signature.toLatin1().constData());
        QVERIFY2(index >= 0, qPrintable(signature + QStringLiteral(" is not invokable")));
        const QMetaMethod method = mo.method(index);
        QCOMPARE(method.methodType(), QMetaMethod::Method);
        QCOMPARE(method.access(), QMetaMethod::Public);
    }
}

void AISecretsTest::_keySavedWhilePendingIsTheKeyTheNextStartUses()
{
    const QString newKey = QStringLiteral("test-claude-key-new");
    _settings->setValue(kClaudeIni, kClaude);
    _settings->sync();
    FakeSecretBackend backend;
    backend.unavailable = true;
    auto secrets = std::make_unique<AISecrets>(std::make_unique<FakeBackendView>(&backend), _settings.get());
    QVERIFY(secrets->migrationPending());
    QCOMPARE(secrets->claudeKey(), kClaude);

    // The store comes back, but the settings file cannot be changed any more
    backend.unavailable = false;
    QVERIFY(QFile::setPermissions(_iniPath, QFileDevice::ReadUser));
    const bool saved = secrets->setClaudeKey(newKey);

    // The save is refused, so nothing may have changed: not the store, not the file, not the key in use
    QVERIFY(!saved);
    QVERIFY(!backend.values.contains(kClaudeName));
    QVERIFY(_iniContains(kClaudeIni));
    QCOMPARE(_iniValue(kClaudeIni), kClaude);
    QVERIFY(secrets->migrationPending());
    QCOMPARE(secrets->claudeKey(), kClaude);

    // The next start has no in-memory state of this run, only the file and the store, so close this run's QSettings
    // first, then make the file writable again so the migration can finish.
    secrets.reset();
    _settings.reset();
    QVERIFY(QFile::setPermissions(_iniPath, QFileDevice::ReadUser | QFileDevice::WriteUser));
    QSettings nextSettings(_iniPath, QSettings::IniFormat);
    const AISecrets next(std::make_unique<FakeBackendView>(&backend), &nextSettings);
    QCOMPARE(next.claudeKey(), kClaude);
    QCOMPARE(backend.values.value(kClaudeName), kClaude);
}

void AISecretsTest::_setKeyWhilePendingRestoresIniCopyWhenBackendWriteFails()
{
    const QString newKey = QStringLiteral("test-claude-key-new");
    _settings->setValue(kClaudeIni, kClaude);
    _settings->sync();
    FakeSecretBackend backend;
    backend.unavailable = true;
    const auto secrets = std::make_unique<AISecrets>(std::make_unique<FakeBackendView>(&backend), _settings.get());
    QVERIFY(secrets->migrationPending());

    // The store is back but refuses the write; the file can still be changed, so its copy is removed and must be put
    // back
    backend.unavailable = false;
    backend.failWrite = true;
    QSignalSpy claudeSpy(secrets.get(), &AISecrets::claudeKeyChanged);

    QVERIFY(!secrets->setClaudeKey(newKey));

    QVERIFY(_iniContains(kClaudeIni));
    QCOMPARE(_iniValue(kClaudeIni), kClaude);
    QCOMPARE(secrets->claudeKey(), kClaude);
    QVERIFY(secrets->migrationPending());
    QVERIFY(!backend.values.contains(kClaudeName));
    QCOMPARE(backend.writeCalls, 1);
    QCOMPARE(claudeSpy.count(), 0);
}

void AISecretsTest::_clearKeyWhilePendingWhenIniCannotBeChangedReturnsFalseAndChangesNothing_data()
{
    QTest::addColumn<bool>("storeHoldsValue");

    QTest::newRow("store has nothing (NotFound)") << false;
    QTest::newRow("store has a value (Ok)") << true;
}

void AISecretsTest::_clearKeyWhilePendingWhenIniCannotBeChangedReturnsFalseAndChangesNothing()
{
    QFETCH(bool, storeHoldsValue);
    _settings->setValue(kClaudeIni, kClaude);
    _settings->sync();
    FakeSecretBackend backend;
    backend.unavailable = true;
    const auto secrets = std::make_unique<AISecrets>(std::make_unique<FakeBackendView>(&backend), _settings.get());
    QVERIFY(secrets->migrationPending());

    backend.unavailable = false;
    if (storeHoldsValue) {
        backend.values.insert(kClaudeName, kClaude);
    }
    QVERIFY(QFile::setPermissions(_iniPath, QFileDevice::ReadUser));
    QSignalSpy claudeSpy(secrets.get(), &AISecrets::claudeKeyChanged);

    QVERIFY(!secrets->clearClaudeKey());

    QCOMPARE(backend.removeCalls, 1);
    QVERIFY(_iniContains(kClaudeIni));
    QCOMPARE(_iniValue(kClaudeIni), kClaude);
    QVERIFY(secrets->hasClaudeKey());
    QCOMPARE(secrets->claudeKey(), kClaude);
    QVERIFY(secrets->migrationPending());
    QCOMPARE(claudeSpy.count(), 0);
}

void AISecretsTest::_clearKeyWhenBackendRemoveFailsReturnsFalseAndKeepsKey_data()
{
    QTest::addColumn<int>("result");

    QTest::newRow("remove unavailable") << static_cast<int>(SecretResult::Unavailable);
    QTest::newRow("remove error") << static_cast<int>(SecretResult::Error);
}

void AISecretsTest::_clearKeyWhenBackendRemoveFailsReturnsFalseAndKeepsKey()
{
    QFETCH(int, result);
    FakeSecretBackend backend;
    const auto secrets = std::make_unique<AISecrets>(std::make_unique<FakeBackendView>(&backend), _settings.get());
    QVERIFY(secrets->setClaudeKey(kClaude));
    backend.failRemove = true;
    backend.removeResult = static_cast<SecretResult>(result);
    QSignalSpy claudeSpy(secrets.get(), &AISecrets::claudeKeyChanged);

    QVERIFY(!secrets->clearClaudeKey());

    QVERIFY(secrets->hasClaudeKey());
    QCOMPARE(secrets->claudeKey(), kClaude);
    QCOMPARE(claudeSpy.count(), 0);
    QCOMPARE(backend.values.value(kClaudeName), kClaude);
}

void AISecretsTest::_setKeyWhilePendingWithWorkingBackendRemovesIniCopyAndEndsPending()
{
    const QString newKey = QStringLiteral("test-claude-key-new");
    _settings->setValue(kClaudeIni, kClaude);
    _settings->sync();
    FakeSecretBackend backend;
    backend.unavailable = true;
    const auto secrets = std::make_unique<AISecrets>(std::make_unique<FakeBackendView>(&backend), _settings.get());
    QVERIFY(secrets->migrationPending());
    backend.unavailable = false;
    QSignalSpy claudeSpy(secrets.get(), &AISecrets::claudeKeyChanged);
    QSignalSpy storeSpy(secrets.get(), &AISecrets::storeChanged);

    QVERIFY(secrets->setClaudeKey(newKey));

    QCOMPARE(backend.values.value(kClaudeName), newKey);
    QVERIFY(!_iniContains(kClaudeIni));
    QVERIFY(!secrets->migrationPending());
    QCOMPARE(storeSpy.count(), 1);
    QCOMPARE(claudeSpy.count(), 1);
    QCOMPARE(secrets->claudeKey(), newKey);
}

void AISecretsTest::_clearKeyWhilePendingRemovesIniCopyToo()
{
    _settings->setValue(kClaudeIni, kClaude);
    _settings->sync();
    FakeSecretBackend backend;
    backend.unavailable = true;
    auto secrets = std::make_unique<AISecrets>(std::make_unique<FakeBackendView>(&backend), _settings.get());
    QVERIFY(secrets->migrationPending());
    backend.unavailable = false;

    QVERIFY(secrets->clearClaudeKey());

    QVERIFY(!_iniContains(kClaudeIni));
    QVERIFY(!secrets->hasClaudeKey());
    QVERIFY(!secrets->migrationPending());
    secrets.reset();
    _settings.reset();
    QSettings nextSettings(_iniPath, QSettings::IniFormat);
    const AISecrets next(std::make_unique<FakeBackendView>(&backend), &nextSettings);
    QVERIFY(!next.hasClaudeKey());
    QCOMPARE(next.claudeKey(), QString());
}

void AISecretsTest::_oneKeyMigratesWhileTheOtherStaysPendingInTheIni()
{
    _settings->setValue(kClaudeIni, kClaude);
    _settings->setValue(kGroqIni, kGroq);
    _settings->sync();
    FakeSecretBackend backend;
    backend.failWriteFor(kGroqName);

    const auto secrets = std::make_unique<AISecrets>(std::make_unique<FakeBackendView>(&backend), _settings.get());

    QVERIFY(!_iniContains(kClaudeIni));
    QCOMPARE(backend.values.value(kClaudeName), kClaude);
    QCOMPARE(secrets->claudeKey(), kClaude);
    QVERIFY(secrets->hasClaudeKey());
    QCOMPARE(_iniValue(kGroqIni), kGroq);
    QCOMPARE(secrets->groqKey(), kGroq);
    QVERIFY(secrets->hasGroqKey());
    QVERIFY(secrets->migrationPending());
}

void AISecretsTest::_clearKeyWhenNothingIsStoredSucceedsWithoutSignal()
{
    FakeSecretBackend backend;
    const auto secrets = std::make_unique<AISecrets>(std::make_unique<FakeBackendView>(&backend), _settings.get());
    QSignalSpy claudeSpy(secrets.get(), &AISecrets::claudeKeyChanged);
    QSignalSpy storeSpy(secrets.get(), &AISecrets::storeChanged);

    QVERIFY(secrets->clearClaudeKey());

    QCOMPARE(claudeSpy.count(), 0);
    QCOMPARE(storeSpy.count(), 0);
    QVERIFY(!secrets->hasClaudeKey());
    QVERIFY(!secrets->migrationPending());
}

void AISecretsTest::_secondAISecretsOnSameBackendDoesNotMigrateAgain()
{
    _settings->setValue(kClaudeIni, kClaude);
    _settings->sync();
    FakeSecretBackend backend;
    {
        const AISecrets first(std::make_unique<FakeBackendView>(&backend), _settings.get());
        QVERIFY(!first.migrationPending());
    }
    QVERIFY(!_iniContains(kClaudeIni));
    _settings.reset();
    backend.resetCounters();

    QSettings nextSettings(_iniPath, QSettings::IniFormat);
    const AISecrets second(std::make_unique<FakeBackendView>(&backend), &nextSettings);

    QCOMPARE(backend.writeCalls, 0);
    QVERIFY(!second.migrationPending());
    QVERIFY(second.hasClaudeKey());
    QCOMPARE(second.claudeKey(), kClaude);
}

void AISecretsTest::_plainBackendKeepsKeysInTheIni()
{
    _settings->setValue(kClaudeIni, kClaude);
    _settings->sync();
    const auto secrets =
        std::make_unique<AISecrets>(std::make_unique<PlainSettingsBackend>(_settings.get()), _settings.get());

    QVERIFY(secrets->storedInSettingsFile());
    QCOMPARE(secrets->storeKind(), QStringLiteral("settings-file"));
    QVERIFY(!secrets->migrationPending());
    QCOMPARE(_iniValue(kClaudeIni), kClaude);
    QVERIFY(secrets->hasClaudeKey());
    QCOMPARE(secrets->claudeKey(), kClaude);

    QSignalSpy claudeSpy(secrets.get(), &AISecrets::claudeKeyChanged);
    QVERIFY(secrets->setGroqKey(kGroq));
    QCOMPARE(_iniValue(kGroqIni), kGroq);
    QCOMPARE(secrets->groqKey(), kGroq);
    QVERIFY(secrets->hasGroqKey());

    QVERIFY(secrets->setClaudeKey(QStringLiteral("test-claude-key-new")));
    QCOMPARE(_iniValue(kClaudeIni), QStringLiteral("test-claude-key-new"));
    QCOMPARE(secrets->claudeKey(), QStringLiteral("test-claude-key-new"));
    QCOMPARE(claudeSpy.count(), 1);

    QVERIFY(secrets->clearClaudeKey());
    QVERIFY(!_iniContains(kClaudeIni));
    QVERIFY(!secrets->hasClaudeKey());
    QCOMPARE(secrets->claudeKey(), QString());
    QVERIFY(secrets->clearGroqKey());
    QVERIFY(!_iniContains(kGroqIni));
    QVERIFY(!secrets->migrationPending());
}

void AISecretsTest::_defaultBackendUnderUnitTestsIsMemory()
{
    const std::unique_ptr<SecretBackend> backend = createDefaultSecretBackend();

    QVERIFY(backend);
    QCOMPARE(backend->kind(), QStringLiteral("memory"));
    QVERIFY(!backend->storesInSettingsFile());
}

UT_REGISTER_TEST(AISecretsTest, TestLabel::Unit)
