#include "ClearStoredAISecrets.h"

#include <memory>

#include "AISecrets.h"
#include "QGCLoggingCategory.h"
#include "SecretBackendFactory.h"

QGC_LOGGING_CATEGORY(ClearStoredAISecretsLog, "DhhSecrets.ClearStoredAISecrets")

void clearStoredAISecrets()
{
    const std::unique_ptr<SecretBackend> backend = createDefaultSecretBackend();
    if (!backend) {
        return;
    }

    for (const QLatin1StringView name : {AISecrets::CLAUDE_API_KEY, AISecrets::GROQ_API_KEY}) {
        const SecretResult result = backend->remove(QString(name));
        if (result != SecretResult::Ok && result != SecretResult::NotFound) {
            qCDebug(ClearStoredAISecretsLog) << "Could not remove" << name << "from" << backend->kind();
        }
    }
}
