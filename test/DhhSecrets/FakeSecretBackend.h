#pragma once

#include <QtCore/QHash>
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
    bool unavailable = false;           ///< isAvailable() is false and read/write/remove return Unavailable
    bool failWrite = false;             ///< write() returns Error and stores nothing
    bool failRead = false;              ///< read() returns Error
    bool corruptReadBack = false;       ///< read() returns a value different from the one stored
    bool storesInSettingsFileFlag = false;  ///< what storesInSettingsFile() returns

    /// Stored values, readable and seedable by tests
    QHash<QString, QString> values;

    // Recorded calls
    int readCalls = 0;
    int writeCalls = 0;
    int removeCalls = 0;
    QStringList writtenNames;  ///< name of every write() call, in order

    int totalCalls() const { return readCalls + writeCalls + removeCalls; }
    void resetCounters();
};
