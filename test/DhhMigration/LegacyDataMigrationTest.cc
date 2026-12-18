#include "LegacyDataMigrationTest.h"

#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QLoggingCategory>
#include <QtCore/QScopeGuard>
#include <QtCore/QSet>
#include <QtCore/QSettings>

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

void LegacyDataMigrationTest::_pendingLeavesStrayNewIniInPlace()
{
    _seedOldIni(true);
    const QByteArray stray("[General]\nstray=1\n");
    QVERIFY(writeBytes(_paths.newIni, stray));
    FakeSecretBackend backend;
    backend.failWrite = true;

    QCOMPARE(resultName(_migrate(backend)), QStringLiteral("KeyStorePending"));

    QCOMPARE(readBytes(_paths.newIni), stray);
    QVERIFY(!QFile::exists(_paths.newIni + QStringLiteral(".pre-migration")));
    QVERIFY(!QFile::exists(_paths.marker));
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
    FakeSecretBackend okBackend;
    const Result migrated = _migrate(okBackend);

    QCOMPARE(resultName(pending), QStringLiteral("KeyStorePending"));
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

void LegacyDataMigrationTest::_secondRunPendingRetriesOnlyFailedKey()
{
    _seedOldIni(true);
    FakeSecretBackend backend;
    backend.failWriteFor(kGroqName);

    QCOMPARE(resultName(_migrate(backend)), QStringLiteral("KeyStorePending"));
    QCOMPARE(backend.values.value(kClaudeName), kClaudeValue);
    QVERIFY(!backend.values.contains(kGroqName));

    backend.failWriteNames.clear();
    backend.resetCounters();

    QCOMPARE(resultName(_migrate(backend)), QStringLiteral("Migrated"));
    QCOMPARE(backend.writtenNames, QStringList{kGroqName});
    QCOMPARE(backend.values.value(kGroqName), kGroqValue);
    QVERIFY(QFile::exists(_paths.marker));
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

void LegacyDataMigrationTest::_unusableStoreCopiesNothingAndNextRunRecovers_data()
{
    QTest::addColumn<QString>("fault");

    QTest::newRow("store unavailable") << QStringLiteral("unavailable");
    QTest::newRow("write fails") << QStringLiteral("failWrite");
    QTest::newRow("read fails") << QStringLiteral("failRead");
    QTest::newRow("read-back differs") << QStringLiteral("corruptReadBack");
    QTest::newRow("write fails for Claude only") << QStringLiteral("failWriteClaude");
}

void LegacyDataMigrationTest::_unusableStoreCopiesNothingAndNextRunRecovers()
{
    QFETCH(QString, fault);

    _seedOldIni(true);
    FakeSecretBackend backend;
    backend.unavailable = (fault == QLatin1String("unavailable"));
    backend.failWrite = (fault == QLatin1String("failWrite"));
    backend.failRead = (fault == QLatin1String("failRead"));
    backend.corruptReadBack = (fault == QLatin1String("corruptReadBack"));
    if (fault == QLatin1String("failWriteClaude")) {
        backend.failWriteFor(kClaudeName);
    }

    QCOMPARE(resultName(_migrate(backend)), QStringLiteral("KeyStorePending"));

    QVERIFY2(!QFile::exists(_paths.newIni), "the INI was copied although a key is still in plaintext");
    QVERIFY2(!QFile::exists(_paths.marker), "marker written although the keys are not in the store");
    QVERIFY2(hasKeyLine(_paths.oldIni, kClaudeName), "the Claude key line was lost from the old INI");

    backend.unavailable = false;
    backend.failWrite = false;
    backend.failRead = false;
    backend.corruptReadBack = false;
    backend.failWriteNames.clear();

    QCOMPARE(resultName(_migrate(backend)), QStringLiteral("Migrated"));
    QCOMPARE(backend.values.value(kClaudeName), kClaudeValue);
    QCOMPARE(backend.values.value(kGroqName), kGroqValue);
    const QByteArray newBytes = readBytes(_paths.newIni);
    QVERIFY(!newBytes.isEmpty());
    QVERIFY2(!newBytes.contains(kClaudeValue.toUtf8()), "new INI holds the plaintext Claude key");
    QVERIFY2(!newBytes.contains(kGroqValue.toUtf8()), "new INI holds the plaintext Groq key");
    QVERIFY(QFile::exists(_paths.marker));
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

UT_REGISTER_TEST(LegacyDataMigrationTest, TestLabel::Unit)
