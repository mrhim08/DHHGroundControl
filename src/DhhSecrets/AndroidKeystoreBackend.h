#pragma once

#include "SecretBackend.h"

class AndroidKeystoreBackend : public SecretBackend
{
public:
    AndroidKeystoreBackend() = default;

    bool isAvailable() const override;
    SecretResult read(const QString& name, QString& value) override;
    SecretResult write(const QString& name, const QString& value) override;
    SecretResult remove(const QString& name) override;
    QString kind() const override;
    bool storesInSettingsFile() const override;

private:
    /// Forgets the cached availability when the Keystore failed
    SecretResult _track(SecretResult result);

    mutable bool _available = false;  // Cached while true; cleared by an Unavailable result, a failure is retried
};
