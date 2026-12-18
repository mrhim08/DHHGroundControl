#include "LegacyDataMigration.h"

#include <QtCore/QCryptographicHash>
#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QSettings>

#include "AISecrets.h"
#include "AISettings.h"
#include "QGCLoggingCategory.h"
#include "SecretBackend.h"
#include "SecretMigration.h"

// Debug only: a failure here is retried at the next start and must not alarm the user or fail unit tests
QGC_LOGGING_CATEGORY(LegacyDataMigrationLog, "Utilities.LegacyDataMigration")

namespace LegacyDataMigration {

namespace {

QString aiSettingsKey(const QString& name)
{
    return QString::fromLatin1(AISettings::settingsGroup) + QLatin1Char('/') + name;
}

/// Moves both AI keys from \a oldIni into \a backend. Returns the names still only in the INI.
QStringList moveAiKeys(const QString& oldIni, SecretBackend& backend)
{
    QSettings settings(oldIni, QSettings::IniFormat);
    const QString group = QString::fromLatin1(AISettings::settingsGroup);
    QStringList pending;
    for (const QLatin1StringView name : {AISecrets::CLAUDE_API_KEY, AISecrets::GROQ_API_KEY}) {
        if (migrateSecretFromSettings(settings, group, QString(name), backend) == MigrationState::Pending) {
            qCDebug(LegacyDataMigrationLog) << name << "could not be moved to the secret store, it goes with the copy";
            pending.append(QString(name));
        }
    }
    return pending;
}

/// Removes \a names from \a oldIni once the copy holds them, so the keys are moved and never doubled
bool removeKeysFromOldIni(const QString& oldIni, const QStringList& names)
{
    QSettings settings(oldIni, QSettings::IniFormat);
    for (const QString& name : names) {
        settings.remove(aiSettingsKey(name));
    }
    settings.sync();
    return settings.status() == QSettings::NoError;
}

/// Empty when the file cannot be read
QByteArray sha256(const QString& path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return QByteArray();
    }
    QCryptographicHash hash(QCryptographicHash::Sha256);
    if (!hash.addData(&file)) {
        return QByteArray();
    }
    return hash.result();
}

/// A new INI without the marker is not the result of a finished migration: it is kept under the first free name
bool keepStrayNewIni(const QString& newIni)
{
    const QString base = newIni + QStringLiteral(".pre-migration");
    QString target = base;
    for (int n = 2; QFileInfo::exists(target); ++n) {
        target = base + QLatin1Char('.') + QString::number(n);
    }
    if (!QFile::rename(newIni, target)) {
        qCDebug(LegacyDataMigrationLog) << "Could not keep the existing" << newIni << "as" << target;
        return false;
    }
    return true;
}

bool writeBytes(const QString& path, const QByteArray& bytes)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::NewOnly)) {
        return false;
    }
    const bool written = (file.write(bytes) == bytes.size()) && file.flush();
    file.close();
    return written && (file.error() == QFileDevice::NoError);
}

/// The copy is built and checked under a temporary name in the new INI's directory, then renamed into place
bool copyIni(const QString& oldIni, const QString& newIni)
{
    const QString tmp = newIni + QStringLiteral(".tmp");
    if (QFileInfo::exists(tmp) && !QFile::remove(tmp)) {
        qCDebug(LegacyDataMigrationLog) << "Could not remove the leftover" << tmp;
        return false;
    }

    QFile source(oldIni);
    if (!source.open(QIODevice::ReadOnly)) {
        qCDebug(LegacyDataMigrationLog) << "Could not read" << oldIni;
        return false;
    }
    const QByteArray bytes = source.readAll();
    source.close();

    bool verified = writeBytes(tmp, bytes);
    if (verified) {
        const QByteArray sourceHash = sha256(oldIni);
        verified = !sourceHash.isEmpty() && (sourceHash == sha256(tmp));
    }
    if (verified) {
        // The hash already proves the bytes equal. Key counts are not compared with a QSettings view of oldIni: Qt
        // shares one in-memory state per path, and a failed write to a read-only oldIni earlier in this process
        // (removing a key, for instance) stays in that view, so it would not match the file.
        const QSettings copy(tmp, QSettings::IniFormat);
        verified = (copy.status() == QSettings::NoError);
    }
    if (!verified) {
        qCDebug(LegacyDataMigrationLog) << "Could not write or verify the copy" << tmp;
        QFile::remove(tmp);
        return false;
    }

    // QFile::rename never replaces an existing file
    if (!QFile::rename(tmp, newIni)) {
        qCDebug(LegacyDataMigrationLog) << "Could not rename" << tmp << "to" << newIni;
        QFile::remove(tmp);
        return false;
    }
    return true;
}

}  // namespace

Result migrate(const Paths& paths, SecretBackend& backend)
{
    if (QFileInfo::exists(paths.marker)) {
        return Result::AlreadyMigrated;
    }
    if (!QFileInfo::exists(paths.oldIni)) {
        // The marker still goes down: a Daily INI that appears later must never replace this build's own settings
        const bool written = QDir().mkpath(QFileInfo(paths.marker).path()) && writeBytes(paths.marker, QByteArray());
        if (!written) {
            qCDebug(LegacyDataMigrationLog) << "Could not write the marker" << paths.marker;
        }
        return Result::NothingToMigrate;
    }

    // A key the store cannot take travels in the copy, where the Stable build's AISecrets retries it at each start
    const QStringList pendingKeys = moveAiKeys(paths.oldIni, backend);

    if (QFileInfo::exists(paths.newIni) && !keepStrayNewIni(paths.newIni)) {
        return Result::Failed;
    }
    if (!copyIni(paths.oldIni, paths.newIni)) {
        return Result::Failed;
    }
    // Marker before the key removal: without a marker the next run replaces the new INI with a fresh copy of the old
    // one, so the old one must still hold the keys. A crash between the two leaves the keys in both INIs.
    if (!writeBytes(paths.marker, QByteArray())) {
        qCDebug(LegacyDataMigrationLog) << "Could not write the marker" << paths.marker;
        return Result::Failed;
    }
    if (!pendingKeys.isEmpty() && !removeKeysFromOldIni(paths.oldIni, pendingKeys)) {
        qCDebug(LegacyDataMigrationLog) << "The AI keys copied to the new settings file could not be removed from"
                                        << paths.oldIni << ", it still holds them in plain text";
    }

    qCDebug(LegacyDataMigrationLog) << "Copied" << paths.oldIni << "to" << paths.newIni;
    return Result::Migrated;
}

QString savePathAppFolder(const QString& rootDir, const QString& appName)
{
    const QString dailyName = appName + QStringLiteral(" Daily");
    return QFileInfo(QDir(rootDir).filePath(dailyName)).isDir() ? dailyName : appName;
}

QString mapCacheDir(const QString& cacheDir, const QString& appName)
{
    const QString dailySuffix = QStringLiteral(" Daily");
    if (appName.isEmpty() || appName.endsWith(dailySuffix)) {
        return cacheDir;
    }

    const auto isSeparator = [](QChar c) { return (c == QLatin1Char('/')) || (c == QLatin1Char('\\')); };
    qsizetype end = cacheDir.size();
    while (end >= 0) {
        qsizetype start = end;
        while ((start > 0) && !isSeparator(cacheDir.at(start - 1))) {
            --start;
        }
        if (QStringView(cacheDir).sliced(start, end - start) == appName) {
            const QString dailyDir = cacheDir.left(end) + dailySuffix + cacheDir.mid(end);
            return QFileInfo(dailyDir).isDir() ? dailyDir : cacheDir;
        }
        end = start - 1;
    }
    return cacheDir;
}

QString savePathRoot(const QString& savePath)
{
    QString path = QDir::fromNativeSeparators(savePath);
    // "/" and a drive root such as "C:/" keep their slash: they are their own parent
    const auto isRoot = [](const QString& p) {
        return (p.size() == 1) || ((p.size() == 3) && (p.at(1) == QLatin1Char(':')));
    };
    while (path.endsWith(QLatin1Char('/')) && !isRoot(path)) {
        path.chop(1);
    }
    return QFileInfo(path).path();
}

}  // namespace LegacyDataMigration
