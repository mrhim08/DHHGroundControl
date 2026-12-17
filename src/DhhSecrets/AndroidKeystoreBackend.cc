#include "AndroidKeystoreBackend.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QJniEnvironment>
#include <QtCore/QJniObject>

#include "QGCLoggingCategory.h"

QGC_LOGGING_CATEGORY(AndroidKeystoreBackendLog, "DhhSecrets.AndroidKeystoreBackend")

// Secrets sealed by android/src/org/mavlink/qgroundcontrol/DhhSecretStore.java with a key in the Android Keystore.
// Built for Android only (see CMakeLists.txt).

namespace {

constexpr const char* JAVA_CLASS = "org/mavlink/qgroundcontrol/DhhSecretStore";

// DhhSecretStore's STATUS_ constants; 0 is unused so a failed call never reads as Ok
constexpr jint STATUS_OK = 1;
constexpr jint STATUS_NOT_FOUND = 2;
constexpr jint STATUS_UNAVAILABLE = 3;
constexpr jint STATUS_ERROR = 4;

SecretResult toResult(jint status)
{
    switch (status) {
        case STATUS_OK:
            return SecretResult::Ok;
        case STATUS_NOT_FOUND:
            return SecretResult::NotFound;
        case STATUS_UNAVAILABLE:
            return SecretResult::Unavailable;
        case STATUS_ERROR:
        default:
            return SecretResult::Error;
    }
}

/// Clears a pending Java exception; true if there was one
bool javaExceptionCleared(QJniEnvironment& env, const char* method)
{
    if (env.checkAndClearExceptions()) {
        qCWarning(AndroidKeystoreBackendLog) << "Java exception in" << method;
        return true;
    }
    return false;
}

}  // namespace

bool AndroidKeystoreBackend::isAvailable() const
{
    if (_available) {
        return true;
    }

    QJniEnvironment env;
    const jboolean available =
        QJniObject::callStaticMethod<jboolean>(JAVA_CLASS, "isAvailable", "(Landroid/content/Context;)Z",
                                               QNativeInterface::QAndroidApplication::context().object());
    if (javaExceptionCleared(env, "isAvailable")) {
        return false;
    }

    _available = available;
    return _available;
}

SecretResult AndroidKeystoreBackend::read(const QString& name, QString& value)
{
    QJniEnvironment env;
    const jclass stringClass = env.findClass("java/lang/String");
    if (javaExceptionCleared(env, "findClass") || !stringClass) {
        return SecretResult::Error;
    }

    // The value comes back in out[0]
    const QJniObject out = QJniObject::fromLocalRef(env->NewObjectArray(1, stringClass, nullptr));
    if (javaExceptionCleared(env, "NewObjectArray") || !out.isValid()) {
        return SecretResult::Error;
    }

    const jint status = QJniObject::callStaticMethod<jint>(
        JAVA_CLASS, "read", "(Landroid/content/Context;Ljava/lang/String;[Ljava/lang/String;)I",
        QNativeInterface::QAndroidApplication::context().object(), QJniObject::fromString(name).object<jstring>(),
        out.object<jobjectArray>());
    if (javaExceptionCleared(env, "read")) {
        return SecretResult::Error;
    }

    // Unavailable (the Keystore failed, nothing deleted) stays Unavailable, never NotFound
    const SecretResult result = _track(toResult(status));
    if (result != SecretResult::Ok) {
        return result;
    }

    const QJniObject element = QJniObject::fromLocalRef(env->GetObjectArrayElement(out.object<jobjectArray>(), 0));
    if (javaExceptionCleared(env, "GetObjectArrayElement") || !element.isValid()) {
        return SecretResult::Error;
    }

    value = element.toString();
    return SecretResult::Ok;
}

SecretResult AndroidKeystoreBackend::write(const QString& name, const QString& value)
{
    QJniEnvironment env;
    const jint status = QJniObject::callStaticMethod<jint>(
        JAVA_CLASS, "write", "(Landroid/content/Context;Ljava/lang/String;Ljava/lang/String;)I",
        QNativeInterface::QAndroidApplication::context().object(), QJniObject::fromString(name).object<jstring>(),
        QJniObject::fromString(value).object<jstring>());
    if (javaExceptionCleared(env, "write")) {
        return SecretResult::Error;
    }

    return _track(toResult(status));
}

SecretResult AndroidKeystoreBackend::remove(const QString& name)
{
    QJniEnvironment env;
    const jint status = QJniObject::callStaticMethod<jint>(
        JAVA_CLASS, "remove", "(Landroid/content/Context;Ljava/lang/String;)I",
        QNativeInterface::QAndroidApplication::context().object(), QJniObject::fromString(name).object<jstring>());
    if (javaExceptionCleared(env, "remove")) {
        return SecretResult::Error;
    }

    return _track(toResult(status));
}

SecretResult AndroidKeystoreBackend::_track(SecretResult result)
{
    if (result == SecretResult::Unavailable) {
        _available = false;
    }
    return result;
}

QString AndroidKeystoreBackend::kind() const
{
    return QStringLiteral("android-keystore");
}

bool AndroidKeystoreBackend::storesInSettingsFile() const
{
    return false;
}
