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
    mutable bool _available = false;  // Cached once true; a failure is retried on the next call
};