#include "LegacyDataMigrationTest.h"

#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QLoggingCategory>
#include <QtCore/QScopeGuard>
#include <QtCore/QSet>
#include <QtCore/QSettings>

#include "AISecrets.h"
#include "FakeSecretBackend.h"
#include "QGCLoggingCategoryManager.h"

using LegacyDataMigration::Result;

namespace {
const QString kClaudeName = QStringLiteral("claudeApiKey");
const QString kGroqName = QStringLiteral("groqApiKey");
const QString kClaudeValue = QStringLiteral("test-key-1");
const QString kGroqValue = QStringLiteral("test-key-2");
const QString kMarkerName = QStringLiteral(".migrated-from-daily");
const QString kIniName = QStringLiteral("settings.ini");

QStringList g_logLines;

void collectingHandler(QtMsgType, const QMessageLogContext&, const QString& message)
{
    g_logLines.append(message);
}

/// Result as text, so a failing QCOMPARE names the outcome instead of printing nothing
QString resultName(Result result)
{
    switch (result) {
        case Result::Migrated:
            return QStringLiteral("Migrated");
        case Result::AlreadyMigrated:
            return QStringLiteral("AlreadyMigrated");
        case Result::NothingToMigrate:
            return QStringLiteral("NothingToMigrate");
        case Result::KeyStorePending:
            return QStringLiteral("KeyStorePending");
        case Result::Failed:
            return QStringLiteral("Failed");
    }
    return QStringLiteral("unknown");
}

QByteArray readBytes(const QString& path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return QByteArray();
    }
    return file.readAll();
}

bool writeBytes(const QString& path, const QByteArray& bytes)
{
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size();
}

/// True when the INI text on disk has a line "<name>=..." (the file itself is read, not a QSettings view)
bool hasKeyLine(const QString& path, const QString& name)
{
    const QString prefix = name + QLatin1Char('=');
    const QStringList lines = QString::fromUtf8(readBytes(path)).split(QLatin1Char('\n'));
    for (const QString& line : lines) {
        if (line.trimmed().startsWith(prefix)) {
            return true;
        }
    }
    return false;
}

/// Names of the files (hidden ones too) directly in \a dir, sorted
QStringList fileNames(const QString& dir)
{
    return QDir(dir).entryList(QDir::Files | QDir::Hidden | QDir::NoDotAndDotDot, QDir::Name);
}

/// Every setting in the INI as "key=value", sorted
QStringList allSettings(const QString& path)
{
    const QSettings settings(path, QSettings::IniFormat);
    QStringList out;
    const QStringList keys = settings.allKeys();
    for (const QString& key : keys) {
        out.append(key + QLatin1Char('=') + settings.value(key).toString());
    }
    out.sort();
    return out;
}

/// Number of AI key lines ("claudeApiKey=", "groqApiKey=") in the INI text on disk
int countKeyLines(const QString& path)
{
    return int(hasKeyLine(path, kClaudeName)) + int(hasKeyLine(path, kGroqName));
}

/// Settings of \a path without the AI key lines, as "key=value", sorted
QStringList allSettingsWithoutKeys(const QString& path)
{
    QStringList out = allSettings(path);
    out.removeAll(QStringLiteral("AI/") + kClaudeName + QLatin1Char('=') + kClaudeValue);
    out.removeAll(QStringLiteral("AI/") + kGroqName + QLatin1Char('=') + kGroqValue);
    return out;
}

/// Collects every log line while alive, with the module's own categories switched on (they log with qCDebug, off by
/// default). The project's category filter decides, so it is driven through its manager and put back afterwards.
class LogCapture
{
public:
    LogCapture()
    {
        g_logLines.clear();
        QGCLoggingCategoryManager* manager = QGCLoggingCategoryManager::instance();
        for (const QString& category : categories()) {
            _wasEnabled.append(manager->isCategoryEnabled(category));
            manager->setCategoryEnabled(category, true);
        }
        _previous = qInstallMessageHandler(collectingHandler);
    }

    ~LogCapture() { stop(); }

    /// Lines since the last take(), oldest first
    QStringList take()
    {
        const QStringList out = g_logLines;
        g_logLines.clear();
        return out;
    }

    void stop()
    {
        if (!_active) {
            return;
        }
        _active = false;
        qInstallMessageHandler(_previous);
        QGCLoggingCategoryManager* manager = QGCLoggingCategoryManager::instance();
        const QStringList names = categories();
        for (qsizetype i = 0; i < names.size(); ++i) {
            manager->setCategoryEnabled(names.at(i), _wasEnabled.at(i));
        }
    }

private:
    static QStringList categories()
    {
        return {QStringLiteral("Utilities.LegacyDataMigration"), QStringLiteral("DhhSecrets.SecretMigration")};
    }

    QtMessageHandler _previous = nullptr;
    QList<bool> _wasEnabled;
    bool _active = true;
};

/// Creates the directories and files (paths relative to \a root); false when any step fails
bool makeTree(const QString& root, const QStringList& dirs, const QStringList& files)
{
    for (const QString& dir : dirs) {
        if (!QDir().mkpath(root + QLatin1Char('/') + dir)) {
            return false;
        }
    }
    for (const QString& file : files) {
        const QString path = root + QLatin1Char('/') + file;
        if (!QDir().mkpath(QFileInfo(path).path()) || !writeBytes(path, QByteArray("x"))) {
            return false;
        }
    }
    return true;
}
}  // namespace

void LegacyDataMigrationTest::init()
{
    UnitTest::init();
    QVERIFY(_dir.isValid());
    _work = _dir.filePath(QStringLiteral("work"));
    QVERIFY(QDir(_work).removeRecursively());
    QVERIFY(QDir().mkpath(_work + QStringLiteral("/old")));
    QVERIFY(QDir().mkpath(_work + QStringLiteral("/new")));
    _paths.oldIni = _work + QStringLiteral("/old/") + kIniName;
    _paths.newIni = _work + QStringLiteral("/new/") + kIniName;
    _paths.marker = _work + QStringLiteral("/new/") + kMarkerName;
}

void LegacyDataMigrationTest::_seedOldIni(bool withAiKeys) const
{
    QSettings settings(_paths.oldIni, QSettings::IniFormat);
    settings.setValue(QStringLiteral("General/theme"), QStringLiteral("dark"));
    settings.setValue(QStringLiteral("General/name"), QString::fromUtf8("test-t\xC3\xAAn-\xE6\xBC\xA2"));
    settings.setValue(QStringLiteral("Units/speed"), 5);
    settings.setValue(QStringLiteral("AI/model"), QStringLiteral("test-model"));
    if (withAiKeys) {
        settings.setValue(QStringLiteral("AI/") + kClaudeName, kClaudeValue);
        settings.setValue(QStringLiteral("AI/") + kGroqName, kGroqValue);
    }
    settings.sync();
}

Result LegacyDataMigrationTest::_migrate(FakeSecretBackend& backend) const
{
    return LegacyDataMigration::migrate(_paths, backend);
}

void LegacyDataMigrationTest::_copyWithoutAiKeysIsByteIdenticalAndWritesMarker()
{
    _seedOldIni(false);
    const QByteArray oldBefore = readBytes(_paths.oldIni);
    QVERIFY(!oldBefore.isEmpty());
    FakeSecretBackend backend;

    QCOMPARE(resultName(_migrate(backend)), QStringLiteral("Migrated"));

    QCOMPARE(readBytes(_paths.newIni), oldBefore);
    QVERIFY(QFile::exists(_paths.marker));
    QCOMPARE(readBytes(_paths.oldIni), oldBefore);
}

void LegacyDataMigrationTest::_aiKeysMoveToStoreAndNeverReachNewIni()
{
    _seedOldIni(true);
    const QStringList before = allSettings(_paths.oldIni);
    FakeSecretBackend backend;

    QCOMPARE(resultName(_migrate(backend)), QStringLiteral("Migrated"));

    QCOMPARE(backend.values.value(kClaudeName), kClaudeValue);
    QCOMPARE(backend.values.value(kGroqName), kGroqValue);

    const QByteArray newBytes = readBytes(_paths.newIni);
    QVERIFY2(!newBytes.isEmpty(), "new INI is missing or empty");
    QVERIFY2(!newBytes.contains(kClaudeValue.toUtf8()), "new INI holds the plaintext Claude key");
    QVERIFY2(!newBytes.contains(kGroqValue.toUtf8()), "new INI holds the plaintext Groq key");
    QVERIFY(!hasKeyLine(_paths.newIni, kClaudeName));
    QVERIFY(!hasKeyLine(_paths.newIni, kGroqName));

    // The old INI changes only by the two key lines
    QVERIFY(!hasKeyLine(_paths.oldIni, kClaudeName));
    QVERIFY(!hasKeyLine(_paths.oldIni, kGroqName));
    QStringList expected = before;
    expected.removeAll(QStringLiteral("AI/") + kClaudeName + QLatin1Char('=') + kClaudeValue);
    expected.removeAll(QStringLiteral("AI/") + kGroqName + QLatin1Char('=') + kGroqValue);
    QCOMPARE(allSettings(_paths.oldIni), expected);

    QCOMPARE(newBytes, readBytes(_paths.oldIni));
    QVERIFY(QFile::exists(_paths.marker));
}

void LegacyDataMigrationTest::_failedMarkerWriteLeavesNoMarkerAndNextRunRecovers()
{
    // The marker goes after the rename: when it cannot be written, the run is a failure and a later run finishes
    _seedOldIni(false);
    _paths.marker = _work + QStringLiteral("/new/missing-dir/") + kMarkerName;
    FakeSecretBackend backend;

    QCOMPARE(resultName(_migrate(backend)), QStringLiteral("Failed"));
    QVERIFY(!QFile::exists(_paths.marker));

    // The copy of run one is in place; run two finds it without a marker, so it is a stray and is kept
    const QByteArray firstCopy = readBytes(_paths.newIni);
    QCOMPARE(firstCopy, readBytes(_paths.oldIni));
    QVERIFY(!firstCopy.isEmpty());

    QVERIFY(QDir().mkpath(_work + QStringLiteral("/new/missing-dir")));
    QCOMPARE(resultName(_migrate(backend)), QStringLiteral("Migrated"));
    QVERIFY(QFile::exists(_paths.marker));
    QCOMPARE(readBytes(_paths.newIni), readBytes(_paths.oldIni));
    QVERIFY2(QFile::exists(_paths.newIni + QStringLiteral(".pre-migration")), "run one's copy was not kept");
    QCOMPARE(readBytes(_paths.newIni + QStringLiteral(".pre-migration")), firstCopy);
}

void LegacyDataMigrationTest::_markerNotWrittenWhenRenameFails()
{
    // The marker's directory exists, the new INI's does not: the copy cannot be put in place (the .tmp write fails
    // before any rename), so there must be no marker. A rename that fails while the .tmp and the marker are both
    // writable cannot be set up the same way on every platform, so that order is checked by reading the code.
    _seedOldIni(false);
    _paths.newIni = _work + QStringLiteral("/new/missing-dir/") + kIniName;
    FakeSecretBackend backend;

    QCOMPARE(resultName(_migrate(backend)), QStringLiteral("Failed"));
    QVERIFY2(!QFile::exists(_paths.marker), "marker written although the new INI could not be put in place");
    QVERIFY(!QFile::exists(_paths.newIni));

    QVERIFY(QDir().mkpath(_work + QStringLiteral("/new/missing-dir")));
    QCOMPARE(resultName(_migrate(backend)), QStringLiteral("Migrated"));
    QVERIFY(QFile::exists(_paths.marker));
    QCOMPARE(readBytes(_paths.newIni), readBytes(_paths.oldIni));
}

void LegacyDataMigrationTest::_noAiKeysAndUnavailableStoreStillMigrates()
{
    _seedOldIni(false);
    FakeSecretBackend backend;
    backend.unavailable = true;

    QCOMPARE(resultName(_migrate(backend)), QStringLiteral("Migrated"));

    QCOMPARE(readBytes(_paths.newIni), readBytes(_paths.oldIni));
    QVERIFY(QFile::exists(_paths.marker));
}

void LegacyDataMigrationTest::_settingsFileBackendCopiesIniAndWritesNothingToBackend()
{
    // The INI is where this platform keeps the keys, so it is copied whole
    _seedOldIni(true);
    const QByteArray oldBefore = readBytes(_paths.oldIni);
    FakeSecretBackend backend;
    backend.storesInSettingsFileFlag = true;

    QCOMPARE(resultName(_migrate(backend)), QStringLiteral("Migrated"));

    QCOMPARE(backend.writeCalls, 0);
    QCOMPARE(readBytes(_paths.newIni), oldBefore);
    QCOMPARE(readBytes(_paths.oldIni), oldBefore);
    QVERIFY(QFile::exists(_paths.marker));
}

void LegacyDataMigrationTest::_pendingKeepsStrayNewIniAsPreMigration()
{
    // Was _pendingLeavesStrayNewIniInPlace (the pending run touched nothing). Now the pending run copies, so the
    // rule "a new INI without a marker is kept as .pre-migration" applies here too.
    _seedOldIni(true);
    const QByteArray oldBefore = readBytes(_paths.oldIni);
    const QByteArray stray("[General]\nstray=1\n");
    QVERIFY(writeBytes(_paths.newIni, stray));
    FakeSecretBackend backend;
    backend.failWrite = true;

    QCOMPARE(resultName(_migrate(backend)), QStringLiteral("Migrated"));

    QVERIFY2(QFile::exists(_paths.newIni + QStringLiteral(".pre-migration")), "the stray new INI was not kept");
    QCOMPARE(readBytes(_paths.newIni + QStringLiteral(".pre-migration")), stray);
    QCOMPARE(readBytes(_paths.newIni), oldBefore);
    QVERIFY(QFile::exists(_paths.marker));
    QCOMPARE(countKeyLines(_paths.oldIni), 0);
}

void LegacyDataMigrationTest::_noKeyValueInLogs()
{
    // The module logs with qCDebug, which is off by default: switch its categories on so lines actually arrive
    g_logLines.clear();
    // The project's own category filter decides, so go through its manager and put the old state back afterwards
    const QStringList categories{QStringLiteral("Utilities.LegacyDataMigration"),
                                 QStringLiteral("DhhSecrets.SecretMigration")};
    QGCLoggingCategoryManager* manager = QGCLoggingCategoryManager::instance();
    QList<bool> wasEnabled;
    for (const QString& category : categories) {
        wasEnabled.append(manager->isCategoryEnabled(category));
        manager->setCategoryEnabled(category, true);
    }
    const QtMessageHandler previous = qInstallMessageHandler(collectingHandler);
    const auto restore = qScopeGuard([&]() {
        qInstallMessageHandler(previous);
        for (qsizetype i = 0; i < categories.size(); ++i) {
            manager->setCategoryEnabled(categories.at(i), wasEnabled.at(i));
        }
    });

    _seedOldIni(true);
    FakeSecretBackend pendingBackend;
    pendingBackend.failWrite = true;
    const Result pending = _migrate(pendingBackend);
    QCOMPARE(resultName(pending), QStringLiteral("Migrated"));
    // The pending run now finishes the migration (it used to stop and be retried), so the second scenario starts
    // from a clean slate: the keys back in the old INI, no new INI, no marker
    QVERIFY(QFile::remove(_paths.newIni));
    QVERIFY(QFile::remove(_paths.marker));
    _seedOldIni(true);
    FakeSecretBackend okBackend;
    const Result migrated = _migrate(okBackend);

    QCOMPARE(resultName(pending), QStringLiteral("Migrated"));
    QCOMPARE(resultName(migrated), QStringLiteral("Migrated"));
    QVERIFY2(!g_logLines.isEmpty(), "no log line was captured, so the check below proves nothing");
    for (const QString& line : std::as_const(g_logLines)) {
        QVERIFY2(!line.contains(kClaudeValue) && !line.contains(kGroqValue), "a log line holds a key value");
    }
    const int captured = g_logLines.size();
    qInstallMessageHandler(previous);
    // Shows in the run output that the check saw real lines
    ignoreLogMessage("default", QtInfoMsg, QRegularExpression(QStringLiteral("captured log lines")));
    qInfo() << "captured log lines:" << captured;
}

void LegacyDataMigrationTest::_markerWithoutOldIni()
{
    QVERIFY(writeBytes(_paths.marker, QByteArray("done")));
    const QStringList newDirBefore = fileNames(_work + QStringLiteral("/new"));
    FakeSecretBackend backend;

    QCOMPARE(resultName(_migrate(backend)), QStringLiteral("AlreadyMigrated"));

    QCOMPARE(fileNames(_work + QStringLiteral("/new")), newDirBefore);
    QCOMPARE(readBytes(_paths.marker), QByteArray("done"));
    QCOMPARE(backend.totalCalls(), 0);
}

void LegacyDataMigrationTest::_partialKeyMoveKeepsOnlyTheUnmovedKeyInNewIni()
{
    // Was _secondRunPendingRetriesOnlyFailedKey. The retry is no longer migrate()'s job: the key that could not be
    // moved travels in the new INI (AISecrets of the Stable build retries it) and the second run does nothing.
    _seedOldIni(true);
    const QStringList before = allSettings(_paths.oldIni);
    FakeSecretBackend backend;
    backend.failWriteFor(kGroqName);

    QCOMPARE(resultName(_migrate(backend)), QStringLiteral("Migrated"));

    QCOMPARE(backend.values.value(kClaudeName), kClaudeValue);
    QVERIFY(!backend.values.contains(kGroqName));
    QVERIFY2(!hasKeyLine(_paths.newIni, kClaudeName), "a key that is in the store is also in the new INI");
    QVERIFY2(hasKeyLine(_paths.newIni, kGroqName), "the unmoved Groq key was lost");
    QStringList expectedNew = before;
    expectedNew.removeAll(QStringLiteral("AI/") + kClaudeName + QLatin1Char('=') + kClaudeValue);
    QCOMPARE(allSettings(_paths.newIni), expectedNew);
    QCOMPARE(countKeyLines(_paths.oldIni), 0);
    QVERIFY(QFile::exists(_paths.marker));

    backend.failWriteNames.clear();
    backend.resetCounters();
    QCOMPARE(resultName(_migrate(backend)), QStringLiteral("AlreadyMigrated"));
    QCOMPARE(backend.totalCalls(), 0);
}

void LegacyDataMigrationTest::_secondRunChangesNothing()
{
    _seedOldIni(true);
    FakeSecretBackend backend;
    QCOMPARE(resultName(_migrate(backend)), QStringLiteral("Migrated"));

    // The user keeps using the Daily build; nothing of that may reach the new INI
    {
        QSettings settings(_paths.oldIni, QSettings::IniFormat);
        settings.setValue(QStringLiteral("Units/altitude"), 7);
        settings.sync();
    }
    const QByteArray newBefore = readBytes(_paths.newIni);
    const QByteArray markerBefore = readBytes(_paths.marker);
    const QByteArray oldBefore = readBytes(_paths.oldIni);
    const QStringList newDirBefore = fileNames(_work + QStringLiteral("/new"));
    backend.resetCounters();

    QCOMPARE(resultName(_migrate(backend)), QStringLiteral("AlreadyMigrated"));

    QCOMPARE(readBytes(_paths.newIni), newBefore);
    QCOMPARE(readBytes(_paths.marker), markerBefore);
    QCOMPARE(readBytes(_paths.oldIni), oldBefore);
    QCOMPARE(fileNames(_work + QStringLiteral("/new")), newDirBefore);
    QCOMPARE(backend.totalCalls(), 0);
}

void LegacyDataMigrationTest::_existingMarkerBlocksMigration()
{
    _seedOldIni(true);
    QVERIFY(writeBytes(_paths.marker, QByteArray("done")));
    const QByteArray oldBefore = readBytes(_paths.oldIni);
    FakeSecretBackend backend;

    QCOMPARE(resultName(_migrate(backend)), QStringLiteral("AlreadyMigrated"));

    QVERIFY(!QFile::exists(_paths.newIni));
    QCOMPARE(readBytes(_paths.oldIni), oldBefore);
    QCOMPARE(backend.totalCalls(), 0);
}

void LegacyDataMigrationTest::_missingDestinationDirectoryFailsWithoutMarkerAndNextRunRecovers()
{
    _seedOldIni(false);
    const QString newDir = _work + QStringLiteral("/new");
    QVERIFY(QDir(newDir).removeRecursively());
    FakeSecretBackend backend;

    QCOMPARE(resultName(_migrate(backend)), QStringLiteral("Failed"));
    QVERIFY(!QFile::exists(_paths.marker));
    QVERIFY(!QFile::exists(_paths.newIni));

    QVERIFY(QDir().mkpath(newDir));
    QCOMPARE(resultName(_migrate(backend)), QStringLiteral("Migrated"));
    QVERIFY(QFile::exists(_paths.marker));
    QCOMPARE(readBytes(_paths.newIni), readBytes(_paths.oldIni));
}

void LegacyDataMigrationTest::_staleTmpFileIsRemovedAndReplaced()
{
    _seedOldIni(false);
    const QString staleTmp = _paths.newIni + QStringLiteral(".tmp");
    QVERIFY(writeBytes(staleTmp, QByteArray("test-leftover-from-a-crashed-run")));
    FakeSecretBackend backend;

    QCOMPARE(resultName(_migrate(backend)), QStringLiteral("Migrated"));

    QVERIFY(!QFile::exists(staleTmp));
    QCOMPARE(readBytes(_paths.newIni), readBytes(_paths.oldIni));
    QCOMPARE(fileNames(_work + QStringLiteral("/new")), (QStringList{kMarkerName, kIniName}));
}

void LegacyDataMigrationTest::_strayNewIniIsKeptAsPreMigration_data()
{
    QTest::addColumn<int>("takenSuffixes");
    QTest::addColumn<QString>("expectedSuffix");

    QTest::newRow("none taken") << 0 << QStringLiteral(".pre-migration");
    QTest::newRow("first taken") << 1 << QStringLiteral(".pre-migration.2");
    QTest::newRow("first two taken") << 2 << QStringLiteral(".pre-migration.3");
}

void LegacyDataMigrationTest::_strayNewIniIsKeptAsPreMigration()
{
    QFETCH(int, takenSuffixes);
    QFETCH(QString, expectedSuffix);

    _seedOldIni(false);
    const QByteArray stray("[General]\nstray=1\n");
    QVERIFY(writeBytes(_paths.newIni, stray));
    const QStringList takenNames{QStringLiteral(".pre-migration"), QStringLiteral(".pre-migration.2")};
    for (int i = 0; i < takenSuffixes; ++i) {
        QVERIFY(writeBytes(_paths.newIni + takenNames.at(i), QByteArray("test-taken-") + QByteArray::number(i)));
    }
    FakeSecretBackend backend;

    QCOMPARE(resultName(_migrate(backend)), QStringLiteral("Migrated"));

    QCOMPARE(readBytes(_paths.newIni + expectedSuffix), stray);
    for (int i = 0; i < takenSuffixes; ++i) {
        QCOMPARE(readBytes(_paths.newIni + takenNames.at(i)), QByteArray("test-taken-") + QByteArray::number(i));
    }
    QCOMPARE(readBytes(_paths.newIni), readBytes(_paths.oldIni));
    QVERIFY(QFile::exists(_paths.marker));
}

void LegacyDataMigrationTest::_keyAlreadyInStoreIsNotOverwritten_data()
{
    QTest::addColumn<bool>("claudeInStore");
    QTest::addColumn<bool>("groqInStore");

    QTest::newRow("claude in store") << true << false;
    QTest::newRow("groq in store") << false << true;
    QTest::newRow("both in store") << true << true;
}

void LegacyDataMigrationTest::_keyAlreadyInStoreIsNotOverwritten()
{
    QFETCH(bool, claudeInStore);
    QFETCH(bool, groqInStore);

    _seedOldIni(true);
    const QString storeClaude = QStringLiteral("test-store-claude");
    const QString storeGroq = QStringLiteral("test-store-groq");
    FakeSecretBackend backend;
    if (claudeInStore) {
        backend.values.insert(kClaudeName, storeClaude);
    }
    if (groqInStore) {
        backend.values.insert(kGroqName, storeGroq);
    }

    QCOMPARE(resultName(_migrate(backend)), QStringLiteral("Migrated"));

    QCOMPARE(backend.values.value(kClaudeName), claudeInStore ? storeClaude : kClaudeValue);
    QCOMPARE(backend.values.value(kGroqName), groqInStore ? storeGroq : kGroqValue);
    QVERIFY2(!(claudeInStore && backend.writtenNames.contains(kClaudeName)),
             "Claude key in the store was written over");
    QVERIFY2(!(groqInStore && backend.writtenNames.contains(kGroqName)), "Groq key in the store was written over");
    // The Daily copy is the stale one: gone from the old INI, never in the new one
    QVERIFY(!hasKeyLine(_paths.oldIni, kClaudeName));
    QVERIFY(!hasKeyLine(_paths.oldIni, kGroqName));
    QVERIFY(!hasKeyLine(_paths.newIni, kClaudeName));
    QVERIFY(!hasKeyLine(_paths.newIni, kGroqName));
    QVERIFY(QFile::exists(_paths.marker));
}

void LegacyDataMigrationTest::_unusableStoreStillCopiesIniAndMovesKeysOutOfOldIni_data()
{
    // Was _unusableStoreCopiesNothingAndNextRunRecovers_data: same five rows
    QTest::addColumn<QString>("fault");

    QTest::newRow("store unavailable") << QStringLiteral("unavailable");
    QTest::newRow("write fails") << QStringLiteral("failWrite");
    QTest::newRow("read fails") << QStringLiteral("failRead");
    QTest::newRow("read-back differs") << QStringLiteral("corruptReadBack");
    QTest::newRow("write fails for Claude only") << QStringLiteral("failWriteClaude");
}

void LegacyDataMigrationTest::_unusableStoreStillCopiesIniAndMovesKeysOutOfOldIni()
{
    // Was _unusableStoreCopiesNothingAndNextRunRecovers (no copy, KeyStorePending, retry next start). Now the INI is
    // copied with the keys that could not be stored, those lines leave the old INI (moved, not doubled), and the
    // marker is written; the Stable build's AISecrets retries the keys from the new INI.
    QFETCH(QString, fault);

    _seedOldIni(true);
    const QStringList before = allSettings(_paths.oldIni);
    FakeSecretBackend backend;
    backend.unavailable = (fault == QLatin1String("unavailable"));
    backend.failWrite = (fault == QLatin1String("failWrite"));
    backend.failRead = (fault == QLatin1String("failRead"));
    backend.corruptReadBack = (fault == QLatin1String("corruptReadBack"));
    if (fault == QLatin1String("failWriteClaude")) {
        backend.failWriteFor(kClaudeName);
    }

    QCOMPARE(resultName(_migrate(backend)), QStringLiteral("Migrated"));

    QVERIFY2(QFile::exists(_paths.newIni), "the INI was not copied");
    QVERIFY2(QFile::exists(_paths.marker), "no marker after the copy");

    // The Claude key never reaches the store in any row; the Groq key does only when just Claude's write failed
    const bool groqStored = (fault == QLatin1String("failWriteClaude"));
    QVERIFY2(hasKeyLine(_paths.newIni, kClaudeName), "the Claude key was not carried over in the new INI");
    QCOMPARE(hasKeyLine(_paths.newIni, kGroqName), !groqStored);
    QCOMPARE(backend.values.contains(kGroqName), groqStored);

    // Moved, not doubled: no key line stays in the old INI, so the plaintext copies do not grow
    QCOMPARE(countKeyLines(_paths.oldIni), 0);
    QCOMPARE(countKeyLines(_paths.oldIni) + countKeyLines(_paths.newIni), groqStored ? 1 : 2);

    // Everything else is copied untouched
    QCOMPARE(allSettingsWithoutKeys(_paths.newIni), allSettingsWithoutKeys(_paths.oldIni));
    QStringList expectedNew = before;
    if (groqStored) {
        expectedNew.removeAll(QStringLiteral("AI/") + kGroqName + QLatin1Char('=') + kGroqValue);
    }
    QCOMPARE(allSettings(_paths.newIni), expectedNew);

    // The migration is over: the next start only sees the marker
    backend.resetCounters();
    const QByteArray newBefore = readBytes(_paths.newIni);
    QCOMPARE(resultName(_migrate(backend)), QStringLiteral("AlreadyMigrated"));
    QCOMPARE(backend.totalCalls(), 0);
    QCOMPARE(readBytes(_paths.newIni), newBefore);
}

void LegacyDataMigrationTest::_pendingKeysStayInOldIniWhenCopyFails()
{
    // The keys leave the old INI only after the copy is in place: a failed copy must not lose them
    _seedOldIni(true);
    const QByteArray oldBefore = readBytes(_paths.oldIni);
    QVERIFY(QDir(_work + QStringLiteral("/new")).removeRecursively());
    FakeSecretBackend backend;
    backend.failWrite = true;

    QCOMPARE(resultName(_migrate(backend)), QStringLiteral("Failed"));

    QVERIFY(!QFile::exists(_paths.marker));
    QVERIFY(!QFile::exists(_paths.newIni));
    QCOMPARE(readBytes(_paths.oldIni), oldBefore);
    QCOMPARE(countKeyLines(_paths.oldIni), 2);

    QVERIFY(QDir().mkpath(_work + QStringLiteral("/new")));
    QCOMPARE(resultName(_migrate(backend)), QStringLiteral("Migrated"));
    QVERIFY(QFile::exists(_paths.marker));
    QCOMPARE(readBytes(_paths.newIni), oldBefore);
    QCOMPARE(countKeyLines(_paths.oldIni), 0);
}

void LegacyDataMigrationTest::_pendingKeyInNewIniIsPickedUpByAISecretsOnALaterStart()
{
    // Integration: migrate() with an unusable store, then the Stable build's AISecrets on the new INI
    _seedOldIni(true);
    FakeSecretBackend backend;
    backend.unavailable = true;
    QCOMPARE(resultName(_migrate(backend)), QStringLiteral("Migrated"));

    // (a) The store is still broken: the key is usable from the INI and the move stays pending
    {
        QSettings settings(_paths.newIni, QSettings::IniFormat);
        const AISecrets secrets(std::make_unique<FakeBackendView>(&backend), &settings);
        QVERIFY2(secrets.hasClaudeKey(), "the key did not reach the new INI");
        QCOMPARE(secrets.claudeKey(), kClaudeValue);
        QVERIFY(secrets.migrationPending());
    }
    QVERIFY(hasKeyLine(_paths.newIni, kClaudeName));

    // (b) The store works on a later start: the key moves into it and leaves the new INI
    backend.unavailable = false;
    {
        QSettings settings(_paths.newIni, QSettings::IniFormat);
        const AISecrets secrets(std::make_unique<FakeBackendView>(&backend), &settings);
        QVERIFY(secrets.hasClaudeKey());
        QCOMPARE(secrets.claudeKey(), kClaudeValue);
        QVERIFY(!secrets.migrationPending());
        QVERIFY(!secrets.storedInSettingsFile());
        settings.sync();
    }
    QCOMPARE(backend.values.value(kClaudeName), kClaudeValue);
    QVERIFY(!hasKeyLine(_paths.newIni, kClaudeName));
    QVERIFY(!hasKeyLine(_paths.newIni, kGroqName));
}

void LegacyDataMigrationTest::_failedMarkerWriteKeepsPendingKeysInOldIni()
{
    // The keys leave the old INI only after the marker is written: with no marker the next start copies the old INI
    // over the new one again, so a removed key would then survive only in .pre-migration.
    _seedOldIni(true);
    const QByteArray oldBefore = readBytes(_paths.oldIni);
    _paths.marker = _work + QStringLiteral("/new/missing-dir/") + kMarkerName;
    FakeSecretBackend backend;
    backend.unavailable = true;

    QCOMPARE(resultName(_migrate(backend)), QStringLiteral("Failed"));

    QVERIFY(!QFile::exists(_paths.marker));
    QVERIFY2(countKeyLines(_paths.oldIni) + countKeyLines(_paths.newIni) > 0, "the keys are in neither INI");
    QVERIFY2(countKeyLines(_paths.oldIni) == 2, "the keys left the old INI although no marker was written");
    QCOMPARE(readBytes(_paths.oldIni), oldBefore);

    QVERIFY(QDir().mkpath(_work + QStringLiteral("/new/missing-dir")));
    QCOMPARE(resultName(_migrate(backend)), QStringLiteral("Migrated"));
    QVERIFY(QFile::exists(_paths.marker));
    QCOMPARE(countKeyLines(_paths.newIni), 2);
    QCOMPARE(countKeyLines(_paths.oldIni), 0);
    QVERIFY(hasKeyLine(_paths.newIni, kClaudeName));
    QVERIFY(hasKeyLine(_paths.newIni, kGroqName));
}

void LegacyDataMigrationTest::_unstrippableOldIniStillMigratesAndLogs()
{
    // The copy is in place but the keys cannot leave a read-only old INI: settings matter more than the second
    // plaintext copy, so the result is still Migrated with the marker, and the failure must be logged.
    _seedOldIni(true);
    const QByteArray oldBefore = readBytes(_paths.oldIni);
    LogCapture capture;

    // Baseline: same unusable store, writable old INI
    FakeSecretBackend baselineBackend;
    baselineBackend.unavailable = true;
    QCOMPARE(resultName(_migrate(baselineBackend)), QStringLiteral("Migrated"));
    const QStringList baselineLines = capture.take();
    QCOMPARE(countKeyLines(_paths.oldIni), 0);

    // Fresh run: no new INI, no marker, keys back in the old INI, which is now read-only
    QVERIFY(QFile::remove(_paths.newIni));
    QVERIFY(QFile::remove(_paths.marker));
    _seedOldIni(true);
    QCOMPARE(readBytes(_paths.oldIni), oldBefore);
    const QString oldDir = QFileInfo(_paths.oldIni).path();
    const QFile::Permissions readOnly = QFile::ReadOwner | QFile::ReadUser;
    const QFile::Permissions readOnlyDir = readOnly | QFile::ExeOwner | QFile::ExeUser;
    const auto restore = qScopeGuard([&]() {
        QFile::setPermissions(oldDir, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner | QFile::ReadUser |
                                          QFile::WriteUser | QFile::ExeUser);
        QFile::setPermissions(_paths.oldIni, QFile::ReadOwner | QFile::WriteOwner | QFile::ReadUser | QFile::WriteUser);
    });
    QVERIFY(QFile::setPermissions(_paths.oldIni, readOnly));
#ifndef Q_OS_WIN
    // A read-only file can still be replaced in a writable directory, so the directory is locked as well
    QVERIFY(QFile::setPermissions(oldDir, readOnlyDir));
#else
    Q_UNUSED(readOnlyDir);
#endif
    {
        // Prove the setup: a plain QSettings write must fail here, otherwise the check below would be empty
        QSettings probe(_paths.oldIni, QSettings::IniFormat);
        probe.setValue(QStringLiteral("Probe/value"), 1);
        probe.sync();
        if (probe.status() == QSettings::NoError) {
            QSKIP("this account can write to a read-only file, so the old INI cannot be made unwritable here");
        }
    }
    capture.take();

    FakeSecretBackend backend;
    backend.unavailable = true;
    const Result result = _migrate(backend);
    const QStringList lines = capture.take();
    capture.stop();

    QCOMPARE(resultName(result), QStringLiteral("Migrated"));
    QVERIFY(QFile::exists(_paths.marker));
    QCOMPARE(readBytes(_paths.newIni), oldBefore);
    QCOMPARE(readBytes(_paths.oldIni), oldBefore);

    // The failed removal is reported with the module's own phrase (removeKeysFromOldIni's caller), never silent; the
    // writable baseline run must not carry that phrase
    const QString phrase = QStringLiteral("could not be removed from");
    bool reported = false;
    for (const QString& line : lines) {
        reported = reported || line.contains(phrase);
        QVERIFY2(!line.contains(kClaudeValue) && !line.contains(kGroqValue), "a log line holds a key value");
    }
    for (const QString& line : baselineLines) {
        QVERIFY2(!line.contains(phrase), "the removal failure was logged although the removal worked");
    }
    QVERIFY2(reported, "the keys could not be removed from the old INI and nothing was logged about it");
}

void LegacyDataMigrationTest::_noOldIniDoesNothing_data()
{
    QTest::addColumn<bool>("strayNewIni");

    QTest::newRow("empty directories") << false;
    QTest::newRow("new INI already there") << true;
}

void LegacyDataMigrationTest::_noOldIniDoesNothing()
{
    // Nothing to copy, but the marker is still written so a Daily INI that appears later is never imported
    QFETCH(bool, strayNewIni);

    const QByteArray stray("[General]\nstray=1\n");
    if (strayNewIni) {
        QVERIFY(writeBytes(_paths.newIni, stray));
    }
    const QStringList newDirBefore = fileNames(_work + QStringLiteral("/new"));
    FakeSecretBackend backend;

    QCOMPARE(resultName(_migrate(backend)), QStringLiteral("NothingToMigrate"));

    QVERIFY2(QFile::exists(_paths.marker), "no marker written");
    QStringList expectedNames = newDirBefore;
    expectedNames.append(kMarkerName);
    expectedNames.sort();
    QCOMPARE(fileNames(_work + QStringLiteral("/new")), expectedNames);
    QVERIFY(!QFile::exists(_paths.oldIni));
    if (strayNewIni) {
        QCOMPARE(readBytes(_paths.newIni), stray);
    }
    QCOMPARE(backend.totalCalls(), 0);
}

void LegacyDataMigrationTest::_noOldIniCreatesMissingMarkerDirectory()
{
    const QString markerDir = _work + QStringLiteral("/new/made-by-migration");
    _paths.marker = markerDir + QLatin1Char('/') + kMarkerName;
    FakeSecretBackend backend;

    QCOMPARE(resultName(_migrate(backend)), QStringLiteral("NothingToMigrate"));

    QVERIFY2(QFile::exists(_paths.marker), "marker directory was not created");
    QCOMPARE(backend.totalCalls(), 0);
}

void LegacyDataMigrationTest::_noOldIniWithUnwritableMarkerLocationStillReportsNothingToMigrate()
{
    // A regular file where the marker's directory should be: the directory cannot be made
    const QString blocker = _work + QStringLiteral("/new/blocker");
    QVERIFY(writeBytes(blocker, QByteArray("x")));
    _paths.marker = blocker + QLatin1Char('/') + kMarkerName;
    FakeSecretBackend backend;

    QCOMPARE(resultName(_migrate(backend)), QStringLiteral("NothingToMigrate"));

    QVERIFY(!QFile::exists(_paths.marker));
    QCOMPARE(backend.totalCalls(), 0);
}

void LegacyDataMigrationTest::_stableFirstThenDailyNeverImports()
{
    const QByteArray stableIni("[General]\nstable=1\n");
    QVERIFY(writeBytes(_paths.newIni, stableIni));
    FakeSecretBackend backend;

    QCOMPARE(resultName(_migrate(backend)), QStringLiteral("NothingToMigrate"));
    QVERIFY(QFile::exists(_paths.marker));

    // The user later installs a dev (Daily) build and runs it once
    _seedOldIni(true);
    const QByteArray oldBefore = readBytes(_paths.oldIni);
    backend.resetCounters();

    QCOMPARE(resultName(_migrate(backend)), QStringLiteral("AlreadyMigrated"));

    QCOMPARE(readBytes(_paths.newIni), stableIni);
    QVERIFY(!QFile::exists(_paths.newIni + QStringLiteral(".pre-migration")));
    QCOMPARE(readBytes(_paths.oldIni), oldBefore);
    QCOMPARE(backend.totalCalls(), 0);
    QVERIFY(backend.values.isEmpty());
}

void LegacyDataMigrationTest::_savePathFolderPrefersExistingDailyDirectory_data()
{
    QTest::addColumn<bool>("plainDir");
    QTest::addColumn<bool>("dailyDir");
    QTest::addColumn<bool>("dailyIsFile");
    QTest::addColumn<QString>("expected");

    const QString plain = QStringLiteral("TestApp");
    const QString daily = QStringLiteral("TestApp Daily");
    QTest::newRow("nothing exists") << false << false << false << plain;
    QTest::newRow("only plain exists") << true << false << false << plain;
    QTest::newRow("only Daily exists") << false << true << false << daily;
    QTest::newRow("both exist") << true << true << false << daily;
    QTest::newRow("Daily is a file, not a directory") << true << false << true << plain;
}

void LegacyDataMigrationTest::_savePathFolderPrefersExistingDailyDirectory()
{
    QFETCH(bool, plainDir);
    QFETCH(bool, dailyDir);
    QFETCH(bool, dailyIsFile);
    QFETCH(QString, expected);

    const QString root = _work + QStringLiteral("/root");
    QVERIFY(QDir().mkpath(root));
    if (plainDir) {
        QVERIFY(QDir().mkpath(root + QStringLiteral("/TestApp")));
    }
    if (dailyDir) {
        QVERIFY(QDir().mkpath(root + QStringLiteral("/TestApp Daily")));
    }
    if (dailyIsFile) {
        QVERIFY(writeBytes(root + QStringLiteral("/TestApp Daily"), QByteArray("x")));
    }

    QCOMPARE(LegacyDataMigration::savePathAppFolder(root, QStringLiteral("TestApp")), expected);
}

void LegacyDataMigrationTest::_mapCacheDirSharesDailyCacheWhenItExists_data()
{
    // Paths are relative to a temporary root; "dirs" and "files" are what exists on disk
    QTest::addColumn<QString>("appName");
    QTest::addColumn<QString>("cacheDir");
    QTest::addColumn<QStringList>("dirs");
    QTest::addColumn<QStringList>("files");
    QTest::addColumn<QString>("expected");

    const QString app = QStringLiteral("TestApp");
    const QString cache = QStringLiteral("TestApp/QGCMapCache");
    const QString dailyCache = QStringLiteral("TestApp Daily/QGCMapCache");

    QTest::newRow("Daily cache exists") << app << cache << QStringList{dailyCache} << QStringList{} << dailyCache;
    QTest::newRow("Daily cache absent") << app << cache << QStringList{cache} << QStringList{} << cache;
    QTest::newRow("both exist") << app << cache << QStringList{cache, dailyCache} << QStringList{} << dailyCache;
    QTest::newRow("Daily app folder without cache folder")
        << app << cache << QStringList{QStringLiteral("TestApp Daily")} << QStringList{} << cache;
    QTest::newRow("Daily cache is a file, not a folder")
        << app << cache << QStringList{cache} << QStringList{dailyCache} << cache;
    QTest::newRow("organisation named like the app, Daily under the app segment")
        << app << QStringLiteral("TestApp/TestApp/cache/QGCMapCache")
        << QStringList{QStringLiteral("TestApp/TestApp Daily/cache/QGCMapCache")} << QStringList{}
        << QStringLiteral("TestApp/TestApp Daily/cache/QGCMapCache");
    QTest::newRow("organisation named like the app, Daily only under the organisation segment")
        << app << QStringLiteral("TestApp/TestApp/cache/QGCMapCache")
        << QStringList{QStringLiteral("TestApp Daily/TestApp/cache/QGCMapCache")} << QStringList{}
        << QStringLiteral("TestApp/TestApp/cache/QGCMapCache");
    QTest::newRow("app name already ends in Daily")
        << QStringLiteral("TestApp Daily") << dailyCache
        << QStringList{dailyCache, QStringLiteral("TestApp Daily Daily/QGCMapCache")} << QStringList{} << dailyCache;
    QTest::newRow("empty app name") << QString() << cache << QStringList{dailyCache} << QStringList{} << cache;
    QTest::newRow("trailing slash, Daily exists")
        << app << cache + QLatin1Char('/') << QStringList{dailyCache} << QStringList{} << dailyCache + QLatin1Char('/');
    QTest::newRow("trailing slash, Daily absent")
        << app << cache + QLatin1Char('/') << QStringList{cache} << QStringList{} << cache + QLatin1Char('/');
    QTest::newRow("path without the app name")
        << app << QStringLiteral("Other/QGCMapCache")
        << QStringList{QStringLiteral("Other Daily/QGCMapCache"), dailyCache} << QStringList{}
        << QStringLiteral("Other/QGCMapCache");
    QTest::newRow("segment only contains the app name")
        << app << QStringLiteral("TestAppX/QGCMapCache") << QStringList{QStringLiteral("TestApp DailyX/QGCMapCache")}
        << QStringList{} << QStringLiteral("TestAppX/QGCMapCache");
    QTest::newRow("app name is the last segment")
        << app << QStringLiteral("Data/TestApp") << QStringList{QStringLiteral("Data/TestApp Daily")} << QStringList{}
        << QStringLiteral("Data/TestApp Daily");
}

void LegacyDataMigrationTest::_mapCacheDirSharesDailyCacheWhenItExists()
{
    QFETCH(QString, appName);
    QFETCH(QString, cacheDir);
    QFETCH(QStringList, dirs);
    QFETCH(QStringList, files);
    QFETCH(QString, expected);

    const QString root = _work + QStringLiteral("/maproot");
    QVERIFY(QDir().mkpath(root));
    QVERIFY(makeTree(root, dirs, files));

    QCOMPARE(LegacyDataMigration::mapCacheDir(root + QLatin1Char('/') + cacheDir, appName),
             root + QLatin1Char('/') + expected);
}

void LegacyDataMigrationTest::_savePathRootIsTheParentFolder_data()
{
    QTest::addColumn<QString>("savePath");
    QTest::addColumn<QString>("expected");

    const QString parent = QStringLiteral("/home/test/Documents");
    QTest::newRow("no trailing slash") << parent + QStringLiteral("/TestApp") << parent;
    QTest::newRow("one trailing slash") << parent + QStringLiteral("/TestApp/") << parent;
    QTest::newRow("two trailing slashes") << parent + QStringLiteral("/TestApp//") << parent;
    QTest::newRow("empty path") << QString() << QString();
#ifdef Q_OS_WIN
    QTest::newRow("Windows drive root") << QStringLiteral("C:/") << QStringLiteral("C:/");
#endif
#ifdef Q_OS_WIN
    // The result is compared with separators normalised, so either style of separator is accepted
    const QString winParent = QStringLiteral("C:/Users/test/Documents");
    QTest::newRow("Windows backslashes") << QStringLiteral("C:\\Users\\test\\Documents\\TestApp") << winParent;
    QTest::newRow("Windows backslashes, trailing backslash")
        << QStringLiteral("C:\\Users\\test\\Documents\\TestApp\\") << winParent;
    QTest::newRow("Windows drive with forward slashes, trailing slash")
        << QStringLiteral("C:/Users/test/Documents/TestApp/") << winParent;
#endif
}

void LegacyDataMigrationTest::_savePathRootIsTheParentFolder()
{
    QFETCH(QString, savePath);
    QFETCH(QString, expected);

    QCOMPARE(QDir::fromNativeSeparators(LegacyDataMigration::savePathRoot(savePath)), expected);
}

UT_REGISTER_TEST(LegacyDataMigrationTest, TestLabel::Unit)
