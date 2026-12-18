#pragma once

#include <QtCore/QString>

class SecretBackend;

/// First-run hand-over from the Daily build's data to the Stable build. Pure: works only on the paths it is given.
namespace LegacyDataMigration {

struct Paths
{
    QString oldIni;  ///< the Daily build's settings file
    QString newIni;  ///< the Stable build's settings file
    QString marker;  ///< written only after newIni is in place; its presence ends the migration for good
};

enum class Result
{
    Migrated,          ///< newIni now holds a copy of oldIni and the marker is written
    AlreadyMigrated,   ///< the marker exists, nothing was touched
    NothingToMigrate,  ///< there is no oldIni: nothing is copied, but the marker is written so it never imports later
    KeyStorePending,   ///< no longer returned: a key the store cannot take is moved with the copy (see migrate)
    Failed             ///< a file step failed: no marker, a later run retries
};

/// Moves the AI keys in oldIni into \a backend, then copies oldIni to newIni and writes the marker. A key the backend
/// cannot take stays in the copy and is then removed from oldIni, so it is moved, never doubled.
Result migrate(const Paths& paths, SecretBackend& backend);

/// Folder name for saved data under \a rootDir on mobile: "<appName> Daily" whenever that directory exists,
/// otherwise \a appName.
QString savePathAppFolder(const QString& rootDir, const QString& appName);

/// Map tile cache folder shared with the Daily build. \a cacheDir is the full path Qt gives this build
/// (".../<appName>/QGCMapCache" on desktop). When the LAST path segment equal to \a appName, renamed to
/// "<appName> Daily", gives a directory that exists on disk, that path is returned (same form as \a cacheDir, a
/// trailing '/' kept); otherwise \a cacheDir unchanged. Also unchanged when \a appName is empty or already ends
/// with " Daily".
QString mapCacheDir(const QString& cacheDir, const QString& appName);

/// Parent folder of \a savePath, whether or not it ends in '/' (or '\' on Windows).
QString savePathRoot(const QString& savePath);

}  // namespace LegacyDataMigration
