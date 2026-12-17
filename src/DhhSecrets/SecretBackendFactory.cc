#include "SecretBackendFactory.h"

#include "AppMessages.h"
#include "PlainSettingsBackend.h"
#include "QGCApplication.h"
#if defined(Q_OS_WIN)
#include "WindowsCredentialBackend.h"
#elif defined(Q_OS_ANDROID)
#include "AndroidKeystoreBackend.h"
#endif

bool MemorySecretBackend::isAvailable() const
{
    return true;
}

SecretResult MemorySecretBackend::read(const QString& name, QString& value)
{
    const auto it = _values.constFind(name);
    if (it == _values.constEnd()) {
        return SecretResult::NotFound;
    }

    value = it.value();
    return SecretResult::Ok;
}

SecretResult MemorySecretBackend::write(const QString& name, const QString& value)
{
    if (name.isEmpty()) {
        return SecretResult::Error;
    }

    _values.insert(name, value);
    return SecretResult::Ok;
}

SecretResult MemorySecretBackend::remove(const QString& name)
{
    return _values.remove(name) ? SecretResult::Ok : SecretResult::NotFound;
}

QString MemorySecretBackend::kind() const
{
    return QStringLiteral("memory");
}

bool MemorySecretBackend::storesInSettingsFile() const
{
    return false;
}

std::unique_ptr<SecretBackend> createDefaultSecretBackend()
{
    if (QGC::runningUnitTests() || (qgcApp() && qgcApp()->simpleBootTest())) {
        return std::make_unique<MemorySecretBackend>();
    }

#if defined(Q_OS_WIN)
    return std::make_unique<WindowsCredentialBackend>();
#elif defined(Q_OS_ANDROID)
    return std::make_unique<AndroidKeystoreBackend>();
#else
    return std::make_unique<PlainSettingsBackend>();
#endif
}
