#include "SecretMigration.h"

#include <QtCore/QSettings>

#include "QGCLoggingCategory.h"

QGC_LOGGING_CATEGORY(SecretMigrationLog, "DhhSecrets.SecretMigration")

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

    if (backend.write(name, value) != SecretResult::Ok) {
        qCDebug(SecretMigrationLog) << "Could not write" << name << "to" << backend.kind();
        return MigrationState::Pending;
    }

    QString readBack;
    if (backend.read(name, readBack) != SecretResult::Ok || readBack != value) {
        qCDebug(SecretMigrationLog) << "Read-back of" << name << "from" << backend.kind() << "failed or differs";
        return MigrationState::Pending;
    }

    settings.remove(settingsKey);
    settings.sync();
    if (settings.status() != QSettings::NoError || settings.contains(settingsKey)) {
        qCDebug(SecretMigrationLog) << "Could not remove" << name << "from the settings file";
        return MigrationState::Pending;
    }

    qCDebug(SecretMigrationLog) << "Moved" << name << "to" << backend.kind();
    return MigrationState::Done;
}
