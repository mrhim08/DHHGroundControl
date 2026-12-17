#pragma once

#include "SecretBackend.h"

class WindowsCredentialBackend : public SecretBackend
{
public:
    WindowsCredentialBackend() = default;

    bool isAvailable() const override;
    SecretResult read(const QString& name, QString& value) override;
    SecretResult write(const QString& name, const QString& value) override;
    SecretResult remove(const QString& name) override;
    QString kind() const override;
    bool storesInSettingsFile() const override;
};
