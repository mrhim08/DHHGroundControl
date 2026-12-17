#pragma once

#include <QtCore/QHash>
#include <QtCore/QSet>
#include <QtCore/QString>
#include <QtCore/QStringList>

#include "SecretBackend.h"

/// In-memory SecretBackend for tests, with switches to simulate each way a real key store can fail. Every call is
/// counted, even a refused one, so tests can assert that nothing was attempted.
class FakeSecretBackend : public SecretBackend
{
public:
    bool isAvailable() const override;
    SecretResult read(const QString& name, QString& value) override;
    SecretResult write(const QString& name, const QString& value) override;
    SecretResult remove(const QString& name) override;
    QString kind() const override;
    bool storesInSettingsFile() const override;

    // Switches
    bool unavailable = false;               ///< isAvailable() is false and read/write/remove return Unavailable
    bool failWrite = false;                 ///< write() returns Error and stores nothing
    bool failRead = false;                  ///< read() returns Error
    bool corruptReadBack = false;           ///< read() returns a value different from the one stored
    bool storesInSettingsFileFlag = false;  ///< what storesInSettingsFile() returns
    bool failRemove = false;                ///< remove() returns removeResult and keeps the stored value
    SecretResult removeResult = SecretResult::Error;  ///< what a failing remove() returns (Unavailable or Error)
    QSet<QString> failWriteNames;                     ///< write() fails only for these names

    /// Stored values, readable and seedable by tests
    QHash<QString, QString> values;

    // Recorded calls
    int readCalls = 0;
    int writeCalls = 0;
    int removeCalls = 0;
    QStringList writtenNames;  ///< name of every write() call, in order

    void failWriteFor(const QString& name) { failWriteNames.insert(name); }

    int totalCalls() const { return readCalls + writeCalls + removeCalls; }

    void resetCounters();
};

/// Forwards every call to a FakeSecretBackend the test owns, so a second AISecrets can be built on the same store
/// ("the next start") while the test keeps the fake alive.
class FakeBackendView : public SecretBackend
{
public:
    explicit FakeBackendView(FakeSecretBackend* target)
        : _target(target)
    {}

    bool isAvailable() const override { return _target->isAvailable(); }

    SecretResult read(const QString& name, QString& value) override { return _target->read(name, value); }

    SecretResult write(const QString& name, const QString& value) override { return _target->write(name, value); }

    SecretResult remove(const QString& name) override { return _target->remove(name); }

    QString kind() const override { return _target->kind(); }

    bool storesInSettingsFile() const override { return _target->storesInSettingsFile(); }

private:
    FakeSecretBackend* _target;
};
