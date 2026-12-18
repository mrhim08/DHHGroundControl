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

/// Moves both AI keys from \a oldIni into \a backend. False when either key is still only in the INI.
bool moveAiKeys(const QString& oldIni, SecretBackend& backend)
{
    QSettings settings(oldIni, QSettings::IniFormat);
    const QString group = QString::fromLatin1(AISettings::settingsGroup);
    bool moved = true;
    for (const QLatin1StringView name : {AISecrets::CLAUDE_API_KEY, AISecrets::GROQ_API_KEY}) {
        if (migrateSecretFromSettings(settings, group, QString(name), backend) == MigrationState::Pending) {
            qCDebug(LegacyDataMigrationLog) << name << "could not be moved to the secret store";
            moved = false;
        }
    }
    return moved;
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
        const QSettings copy(tmp, QSettings::IniFormat);
        const QSettings original(oldIni, QSettings::IniFormat);
        verified = (copy.status() == QSettings::NoError) && (original.status() == QSettings::NoError) &&
                   (copy.allKeys().size() == original.allKeys().size());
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

    // A key still in plaintext must not be copied: the copy would be a second plaintext key
    if (!moveAiKeys(paths.oldIni, backend)) {
        return Result::KeyStorePending;
    }

    if (QFileInfo::exists(paths.newIni) && !keepStrayNewIni(paths.newIni)) {
        return Result::Failed;
    }
    if (!copyIni(paths.oldIni, paths.newIni)) {
        return Result::Failed;
    }
    if (!writeBytes(paths.marker, QByteArray())) {
        qCDebug(LegacyDataMigrationLog) << "Could not write the marker" << paths.marker;
        return Result::Failed;
    }

    qCDebug(LegacyDataMigrationLog) << "Copied" << paths.oldIni << "to" << paths.newIni;
    return Result::Migrated;
}

QString savePathAppFolder(const QString& rootDir, const QString& appName)
{
    const QString dailyName = appName + QStringLiteral(" Daily");
    return QFileInfo(QDir(rootDir).filePath(dailyName)).isDir() ? dailyName : appName;
}

}  // namespace LegacyDataMigration
