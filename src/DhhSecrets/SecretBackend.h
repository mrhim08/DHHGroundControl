#pragma once

#include <QtCore/QString>

enum class SecretResult
{
    Ok,
    NotFound,
    Unavailable,
    Error
};

/// Where a named secret is kept. Synchronous by design: callers are at most a few short calls on the GUI thread.
class SecretBackend
{
public:
    virtual ~SecretBackend() = default;

    virtual bool isAvailable() const = 0;
    virtual SecretResult read(const QString& name, QString& value) = 0;
    virtual SecretResult write(const QString& name, const QString& value) = 0;
    virtual SecretResult remove(const QString& name) = 0;

    /// Short id: "windows-credential-manager", "android-keystore", "settings-file" or "memory"
    virtual QString kind() const = 0;

    /// True only for the backend that keeps secrets in the settings file; migration is skipped for it.
    virtual bool storesInSettingsFile() const = 0;
};
