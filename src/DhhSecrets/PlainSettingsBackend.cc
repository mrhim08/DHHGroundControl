#include "PlainSettingsBackend.h"

#include <QtCore/QSettings>

namespace {
const QString SETTINGS_GROUP = QStringLiteral("AI");
}

PlainSettingsBackend::PlainSettingsBackend(QSettings* settings)
    : _settings(settings)
{
}

bool PlainSettingsBackend::isAvailable() const
{
    return true;
}

SecretResult PlainSettingsBackend::read(const QString& name, QString& value)
{
    if (name.isEmpty()) {
        return SecretResult::Error;
    }

    QSettings defaultSettings;
    QSettings& settings = _settings ? *_settings : defaultSettings;
    const QString key = SETTINGS_GROUP + QLatin1Char('/') + name;
    if (!settings.contains(key)) {
        return SecretResult::NotFound;
    }

    value = settings.value(key).toString();
    return SecretResult::Ok;
}

SecretResult PlainSettingsBackend::write(const QString& name, const QString& value)
{
    if (name.isEmpty()) {
        return SecretResult::Error;
    }

    QSettings defaultSettings;
    QSettings& settings = _settings ? *_settings : defaultSettings;
    settings.setValue(SETTINGS_GROUP + QLatin1Char('/') + name, value);
    settings.sync();
    return (settings.status() == QSettings::NoError) ? SecretResult::Ok : SecretResult::Error;
}

SecretResult PlainSettingsBackend::remove(const QString& name)
{
    if (name.isEmpty()) {
        return SecretResult::Error;
    }

    QSettings defaultSettings;
    QSettings& settings = _settings ? *_settings : defaultSettings;
    const QString key = SETTINGS_GROUP + QLatin1Char('/') + name;
    if (!settings.contains(key)) {
        return SecretResult::NotFound;
    }

    settings.remove(key);
    settings.sync();
    return (settings.status() == QSettings::NoError) ? SecretResult::Ok : SecretResult::Error;
}

QString PlainSettingsBackend::kind() const
{
    return QStringLiteral("settings-file");
}

bool PlainSettingsBackend::storesInSettingsFile() const
{
    return true;
}