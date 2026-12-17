#pragma once

#include <QtCore/QString>

#include "SecretBackend.h"

class QSettings;

enum class MigrationState
{
    NotNeeded,
    Done,
    Pending,
    NotApplicable
};

/// Moves the secret \a name from \a group in \a settings into \a backend. Contract:
/// - the backend stores in the settings file: NotApplicable, nothing touched
/// - the settings value is empty or absent: NotNeeded
/// - the backend is not available: Pending, settings untouched
/// - otherwise write to the backend and read it back; equal: remove the settings key, sync(), Done
/// - write error or read-back mismatch: Pending, settings untouched
/// - a different value already in the backend is overwritten: the settings value wins
/// A secret value is never logged.
MigrationState migrateSecretFromSettings(QSettings& settings, const QString& group, const QString& name,
                                         SecretBackend& backend);
