#pragma once

#include "SecretBackend.h"

class QSettings;

/// Keeps secrets in the settings file's AI group, under the keys the AI SettingsFacts already use.
class PlainSettingsBackend : public SecretBackend
{
public:
    /// \a settings is not owned; null uses a default-constructed QSettings per call.
    explicit PlainSettingsBackend(QSettings* settings = nullptr);

    bool isAvailable() const override;
    SecretResult read(const QString& name, QString& value) override;
    SecretResult write(const QString& name, const QString& value) override;
    SecretResult remove(const QString& name) override;
    QString kind() const override;
    bool storesInSettingsFile() const override;

private:
    QSettings* _settings = nullptr;
};
