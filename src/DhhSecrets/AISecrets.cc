#include "AISecrets.h"

#include <QtCore/QSettings>

#include "QGCLoggingCategory.h"
#include "SecretMigration.h"

QGC_LOGGING_CATEGORY(AISecretsLog, "DhhSecrets.AISecrets")

namespace {
const QString kSettingsGroup = QStringLiteral("AI");

QString settingsKey(QLatin1StringView name)
{
    return kSettingsGroup + QLatin1Char('/') + QString(name);
}
}  // namespace

AISecrets::AISecrets(std::unique_ptr<SecretBackend> backend, QSettings* settings, QObject* parent)
    : QObject(parent)
    , _backend(std::move(backend))
    , _settings(settings)
{
    if (!_settings) {
        _ownedSettings = std::make_unique<QSettings>();
        _settings = _ownedSettings.get();
    }

    _load(CLAUDE_API_KEY, _claudeKey, _claudePending);
    _load(GROQ_API_KEY, _groqKey, _groqPending);
    _migrationPending = _claudePending || _groqPending;
}

AISecrets::~AISecrets() = default;

void AISecrets::_load(QLatin1StringView name, QString& cache, bool& pending)
{
    if (!_backend) {
        return;
    }

    const QString nameString{name};
    const MigrationState state = migrateSecretFromSettings(*_settings, kSettingsGroup, nameString, *_backend);
    if (state == MigrationState::Pending) {
        cache = _settings->value(settingsKey(name)).toString();
        pending = true;
        return;
    }

    QString value;
    const SecretResult result = _backend->read(nameString, value);
    if (result == SecretResult::Ok) {
        cache = value;
    } else if (result != SecretResult::NotFound) {
        qCDebug(AISecretsLog) << "Could not read" << name << "from the secret store, treating it as absent";
    }
}

void AISecrets::_updateMigrationPending()
{
    const bool pending = _claudePending || _groqPending;
    if (pending != _migrationPending) {
        _migrationPending = pending;
        emit storeChanged();
    }
}

bool AISecrets::_set(QLatin1StringView name, const QString& key, QString& cache, bool& pending)
{
    const QString trimmedKey = key.trimmed();
    if (trimmedKey.isEmpty()) {
        return _clear(name, cache, pending);
    }

    if (!_backend) {
        return false;
    }

    // The plain-text copy goes first: if it cannot be removed, nothing is written and the old state stays, so the
    // next start cannot migrate a stale key over the new one.
    const QString staleCopy = pending ? _settings->value(settingsKey(name)).toString() : QString();
    if (pending && !_removeSettingsCopy(name)) {
        qCDebug(AISecretsLog) << "Could not remove the settings file copy of" << name;
        return false;
    }

    if (_backend->write(QString(name), trimmedKey) != SecretResult::Ok) {
        qCDebug(AISecretsLog) << "Could not store" << name;
        if (pending) {
            _settings->setValue(settingsKey(name), staleCopy);
            _settings->sync();
            if (_settings->status() != QSettings::NoError) {
                qCDebug(AISecretsLog) << "Could not restore the settings file copy of" << name;
            }
        }
        return false;
    }

    cache = trimmedKey;
    pending = false;
    _emitKeyChanged(name);
    _updateMigrationPending();
    return true;
}

bool AISecrets::_clear(QLatin1StringView name, QString& cache, bool& pending)
{
    if (!_backend) {
        return false;
    }

    const SecretResult removed = _backend->remove(QString(name));
    if (removed != SecretResult::Ok && removed != SecretResult::NotFound) {
        qCDebug(AISecretsLog) << "Could not remove" << name;
        return false;
    }

    if (!_removeSettingsCopy(name)) {
        qCDebug(AISecretsLog) << "Could not remove the settings file copy of" << name;
        return false;
    }

    const bool hadKey = !cache.isEmpty();
    cache.clear();
    pending = false;
    if (hadKey) {
        _emitKeyChanged(name);
    }
    _updateMigrationPending();
    return true;
}

bool AISecrets::_removeSettingsCopy(QLatin1StringView name)
{
    if (_backend && _backend->storesInSettingsFile()) {
        return true;
    }

    const QString key = settingsKey(name);
    if (!_settings->contains(key)) {
        return true;
    }

    const QString oldValue = _settings->value(key).toString();
    _settings->remove(key);
    _settings->sync();
    // Ask the file itself: the in-memory QSettings no longer has the key even when the write failed
    const QSettings onDisk(_settings->fileName(), _settings->format());
    if (_settings->status() == QSettings::NoError && !onDisk.contains(key)) {
        return true;
    }

    _settings->setValue(key, oldValue);
    return false;
}

void AISecrets::_emitKeyChanged(QLatin1StringView name)
{
    if (name == CLAUDE_API_KEY) {
        emit claudeKeyChanged();
    } else {
        emit groqKeyChanged();
    }
}

bool AISecrets::hasClaudeKey() const
{
    return !_claudeKey.isEmpty();
}

bool AISecrets::hasGroqKey() const
{
    return !_groqKey.isEmpty();
}

QString AISecrets::storeKind() const
{
    return _backend ? _backend->kind() : QString();
}

bool AISecrets::storedInSettingsFile() const
{
    return _backend && _backend->storesInSettingsFile();
}

bool AISecrets::migrationPending() const
{
    return _migrationPending;
}

bool AISecrets::setClaudeKey(const QString& key)
{
    return _set(CLAUDE_API_KEY, key, _claudeKey, _claudePending);
}

bool AISecrets::clearClaudeKey()
{
    return _clear(CLAUDE_API_KEY, _claudeKey, _claudePending);
}

bool AISecrets::setGroqKey(const QString& key)
{
    return _set(GROQ_API_KEY, key, _groqKey, _groqPending);
}

bool AISecrets::clearGroqKey()
{
    return _clear(GROQ_API_KEY, _groqKey, _groqPending);
}

QString AISecrets::claudeKey() const
{
    return _claudeKey;
}

QString AISecrets::groqKey() const
{
    return _groqKey;
}
