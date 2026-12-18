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
/// - the backend already holds a value: it is never written over; remove the settings key, sync(), Done
/// - the backend cannot be read: Pending, nothing written, settings untouched
/// - otherwise write to the backend and read it back; equal: remove the settings key, sync(), Done
/// - write error or read-back mismatch: Pending, settings untouched; after a mismatch the written value is removed
/// - the settings key cannot be removed from the file: Pending
/// A secret value is never logged.
MigrationState migrateSecretFromSettings(QSettings& settings, const QString& group, const QString& name,
                                         SecretBackend& backend);
