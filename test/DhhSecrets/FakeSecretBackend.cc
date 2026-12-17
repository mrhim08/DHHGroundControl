#include "FakeSecretBackend.h"

bool FakeSecretBackend::isAvailable() const
{
    return !unavailable;
}

SecretResult FakeSecretBackend::read(const QString& name, QString& value)
{
    ++readCalls;
    if (unavailable) {
        return SecretResult::Unavailable;
    }
    if (failRead) {
        return SecretResult::Error;
    }

    const auto it = values.constFind(name);
    if (it == values.constEnd()) {
        return SecretResult::NotFound;
    }

    value = corruptReadBack ? it.value() + QStringLiteral("-corrupted") : it.value();
    return SecretResult::Ok;
}

SecretResult FakeSecretBackend::write(const QString& name, const QString& value)
{
    ++writeCalls;
    writtenNames.append(name);
    if (unavailable) {
        return SecretResult::Unavailable;
    }
    if (failWrite || failWriteNames.contains(name)) {
        return SecretResult::Error;
    }

    values.insert(name, value);
    return SecretResult::Ok;
}

SecretResult FakeSecretBackend::remove(const QString& name)
{
    ++removeCalls;
    if (unavailable) {
        return SecretResult::Unavailable;
    }
    if (failRemove) {
        return removeResult;
    }

    return values.remove(name) ? SecretResult::Ok : SecretResult::NotFound;
}

QString FakeSecretBackend::kind() const
{
    return QStringLiteral("fake");
}

bool FakeSecretBackend::storesInSettingsFile() const
{
    return storesInSettingsFileFlag;
}

void FakeSecretBackend::resetCounters()
{
    readCalls = 0;
    writeCalls = 0;
    removeCalls = 0;
    writtenNames.clear();
}
