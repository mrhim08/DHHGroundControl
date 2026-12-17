#include "WindowsCredentialBackend.h"

// clang-format off
#include <windows.h>
#include <wincred.h>
// clang-format on

#include <QtCore/QByteArray>

#include "QGCLoggingCategory.h"

QGC_LOGGING_CATEGORY(WindowsCredentialBackendLog, "DhhSecrets.WindowsCredentialBackend")

namespace {
constexpr QLatin1StringView kTargetPrefix{"DHHGroundControl/AI/"};

std::wstring targetName(const QString& name)
{
    return (QString(kTargetPrefix) + name).toStdWString();
}

void wipe(QByteArray& bytes)
{
    if (!bytes.isEmpty()) {
        SecureZeroMemory(bytes.data(), static_cast<SIZE_T>(bytes.size()));
    }
}
}  // namespace

bool WindowsCredentialBackend::isAvailable() const
{
    return true;
}

SecretResult WindowsCredentialBackend::read(const QString& name, QString& value)
{
    if (name.isEmpty()) {
        return SecretResult::Error;
    }

    const std::wstring target = targetName(name);
    PCREDENTIALW credential = nullptr;
    if (!CredReadW(target.c_str(), CRED_TYPE_GENERIC, 0, &credential)) {
        const DWORD error = GetLastError();
        if (error == ERROR_NOT_FOUND) {
            return SecretResult::NotFound;
        }
        qCWarning(WindowsCredentialBackendLog) << "CredReadW failed for" << name << "with Win32 error" << error;
        return SecretResult::Error;
    }

    QByteArray bytes(reinterpret_cast<const char*>(credential->CredentialBlob),
                     static_cast<qsizetype>(credential->CredentialBlobSize));
    SecureZeroMemory(credential->CredentialBlob, credential->CredentialBlobSize);
    CredFree(credential);
    value = QString::fromUtf8(bytes);
    wipe(bytes);
    return SecretResult::Ok;
}

SecretResult WindowsCredentialBackend::write(const QString& name, const QString& value)
{
    if (name.isEmpty()) {
        return SecretResult::Error;
    }

    QByteArray bytes = value.toUtf8();
    if (bytes.size() > static_cast<qsizetype>(CRED_MAX_CREDENTIAL_BLOB_SIZE)) {
        wipe(bytes);
        qCWarning(WindowsCredentialBackendLog) << "Value of" << name << "is over the credential size limit";
        return SecretResult::Error;
    }

    std::wstring target = targetName(name);
    CREDENTIALW credential = {};
    credential.Type = CRED_TYPE_GENERIC;
    credential.TargetName = target.data();
    credential.CredentialBlobSize = static_cast<DWORD>(bytes.size());
    credential.CredentialBlob = reinterpret_cast<LPBYTE>(bytes.data());
    credential.Persist = CRED_PERSIST_LOCAL_MACHINE;

    const BOOL written = CredWriteW(&credential, 0);
    const DWORD error = written ? ERROR_SUCCESS : GetLastError();
    wipe(bytes);
    if (!written) {
        qCWarning(WindowsCredentialBackendLog) << "CredWriteW failed for" << name << "with Win32 error" << error;
        return SecretResult::Error;
    }

    return SecretResult::Ok;
}

SecretResult WindowsCredentialBackend::remove(const QString& name)
{
    if (name.isEmpty()) {
        return SecretResult::Error;
    }

    const std::wstring target = targetName(name);
    if (!CredDeleteW(target.c_str(), CRED_TYPE_GENERIC, 0)) {
        const DWORD error = GetLastError();
        if (error == ERROR_NOT_FOUND) {
            return SecretResult::NotFound;
        }
        qCWarning(WindowsCredentialBackendLog) << "CredDeleteW failed for" << name << "with Win32 error" << error;
        return SecretResult::Error;
    }

    return SecretResult::Ok;
}

QString WindowsCredentialBackend::kind() const
{
    return QStringLiteral("windows-credential-manager");
}

bool WindowsCredentialBackend::storesInSettingsFile() const
{
    return false;
}
