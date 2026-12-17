#pragma once

#include <memory>

#include <QtCore/QHash>
#include <QtCore/QString>

#include "SecretBackend.h"

/// Keeps secrets in memory only; used while unit tests or the simple boot test run, so they never touch the OS key
/// store or the settings file.
class MemorySecretBackend : public SecretBackend
{
public:
    bool isAvailable() const override;
    SecretResult read(const QString& name, QString& value) override;
    SecretResult write(const QString& name, const QString& value) override;
    SecretResult remove(const QString& name) override;
    QString kind() const override;
    bool storesInSettingsFile() const override;

private:
    QHash<QString, QString> _values;
};

/// Memory while unit tests or the simple boot test run, the Windows Credential Manager on Windows, the Android Keystore
/// on Android, the settings file elsewhere.
std::unique_ptr<SecretBackend> createDefaultSecretBackend();
