#pragma once

#include <memory>

#include <QtCore/QObject>
#include <QtCore/QString>
#include <QtQmlIntegration/QtQmlIntegration>

#include "SecretBackend.h"

class QSettings;

/// The Claude and Groq API keys, kept in the operating system's key store instead of the settings file. QML sees only
/// whether a key is set and where it is stored; the keys themselves are read from C++ only.
class AISecrets : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("")

    Q_PROPERTY(bool hasClaudeKey READ hasClaudeKey NOTIFY claudeKeyChanged)
    Q_PROPERTY(bool hasGroqKey READ hasGroqKey NOTIFY groqKeyChanged)
    Q_PROPERTY(QString storeKind READ storeKind NOTIFY storeChanged)
    Q_PROPERTY(bool storedInSettingsFile READ storedInSettingsFile NOTIFY storeChanged)
    Q_PROPERTY(bool migrationPending READ migrationPending NOTIFY storeChanged)

public:
    static constexpr QLatin1StringView CLAUDE_API_KEY{"claudeApiKey"};
    static constexpr QLatin1StringView GROQ_API_KEY{"groqApiKey"};

    /// \a settings is not owned; null uses the default QSettings.
    AISecrets(std::unique_ptr<SecretBackend> backend, QSettings* settings, QObject* parent = nullptr);
    ~AISecrets() override;

    bool hasClaudeKey() const;
    bool hasGroqKey() const;
    QString storeKind() const;
    bool storedInSettingsFile() const;
    bool migrationPending() const;

    Q_INVOKABLE bool setClaudeKey(const QString& key);
    Q_INVOKABLE bool clearClaudeKey();
    Q_INVOKABLE bool setGroqKey(const QString& key);
    Q_INVOKABLE bool clearGroqKey();

    /// C++ only, deliberately not visible to QML.
    QString claudeKey() const;
    QString groqKey() const;

signals:
    void claudeKeyChanged();
    void groqKeyChanged();
    void storeChanged();

private:
    void _load(QLatin1StringView name, QString& cache, bool& pending);
    bool _set(QLatin1StringView name, const QString& key, QString& cache, bool& pending);
    bool _clear(QLatin1StringView name, QString& cache, bool& pending);
    bool _removeSettingsCopy(QLatin1StringView name);
    void _emitKeyChanged(QLatin1StringView name);
    void _updateMigrationPending();

    std::unique_ptr<SecretBackend> _backend;
    std::unique_ptr<QSettings> _ownedSettings;
    QSettings* _settings = nullptr;
    QString _claudeKey;
    QString _groqKey;
    bool _claudePending = false;
    bool _groqPending = false;
    bool _migrationPending = false;
};
