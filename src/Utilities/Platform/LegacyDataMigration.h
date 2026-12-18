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
    KeyStorePending,   ///< an AI key could not be moved into the secret store: no copy, no marker
    Failed             ///< a file step failed: no marker, a later run retries
};

/// Moves the AI keys in oldIni into \a backend, then copies oldIni to newIni and writes the marker.
Result migrate(const Paths& paths, SecretBackend& backend);

/// Folder name for saved data under \a rootDir on mobile: "<appName> Daily" whenever that directory exists,
/// otherwise \a appName.
QString savePathAppFolder(const QString& rootDir, const QString& appName);

}  // namespace LegacyDataMigration
