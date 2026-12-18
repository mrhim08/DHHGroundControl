#include "SecretMigration.h"

#include <QtCore/QSettings>

#include "QGCLoggingCategory.h"

QGC_LOGGING_CATEGORY(SecretMigrationLog, "DhhSecrets.SecretMigration")

namespace {
MigrationState removeSettingsCopy(QSettings& settings, const QString& settingsKey, const QString& name,
                                  const SecretBackend& backend)
{
    settings.remove(settingsKey);
    settings.sync();
    if (settings.status() != QSettings::NoError || settings.contains(settingsKey)) {
        qCDebug(SecretMigrationLog) << "Could not remove" << name << "from the settings file";
        return MigrationState::Pending;
    }

    qCDebug(SecretMigrationLog) << name << "is now only in" << backend.kind();
    return MigrationState::Done;
}
}  // namespace

MigrationState migrateSecretFromSettings(QSettings& settings, const QString& group, const QString& name,
                                         SecretBackend& backend)
{
    if (backend.storesInSettingsFile()) {
        return MigrationState::NotApplicable;
    }

    const QString settingsKey = group + QLatin1Char('/') + name;
    const QString value = settings.value(settingsKey).toString();
    if (value.isEmpty()) {
        return MigrationState::NotNeeded;
    }

    if (!backend.isAvailable()) {
        qCDebug(SecretMigrationLog) << "Secret store" << backend.kind() << "is not available, keeping" << name
                                    << "in the settings file";
        return MigrationState::Pending;
    }

    // A value already in the backend is newer than the settings copy (another build may have moved or set it), so it
    // is kept and the settings copy is dropped. When the backend cannot be read, nothing may be written over it.
    QString stored;
    const SecretResult existing = backend.read(name, stored);
    if (existing == SecretResult::Ok && !stored.isEmpty()) {
        return removeSettingsCopy(settings, settingsKey, name, backend);
    }
    if (existing != SecretResult::Ok && existing != SecretResult::NotFound) {
        qCDebug(SecretMigrationLog) << "Could not read" << name << "from" << backend.kind() << "before moving it";
        return MigrationState::Pending;
    }

    if (backend.write(name, value) != SecretResult::Ok) {
        qCDebug(SecretMigrationLog) << "Could not write" << name << "to" << backend.kind();
        return MigrationState::Pending;
    }

    QString readBack;
    if (backend.read(name, readBack) != SecretResult::Ok || readBack != value) {
        qCDebug(SecretMigrationLog) << "Read-back of" << name << "from" << backend.kind() << "failed or differs";
        // The backend was empty for this name before the write: put it back, or the next attempt would take the
        // unverified value as the newer one and drop the settings copy
        (void) backend.remove(name);
        return MigrationState::Pending;
    }

    return removeSettingsCopy(settings, settingsKey, name, backend);
}
