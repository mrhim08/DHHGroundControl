#include "AISettings.h"

#include "AISecrets.h"
#include "SecretBackendFactory.h"

DECLARE_SETTINGGROUP(AI, "AI")
    , _secrets(std::make_unique<AISecrets>(createDefaultSecretBackend(), nullptr))
{
}

AISettings::~AISettings() = default;

DECLARE_SETTINGSFACT(AISettings, enableTextToSpeech)
DECLARE_SETTINGSFACT(AISettings, confirmDangerousCommands)
DECLARE_SETTINGSFACT(AISettings, includeVehicleState)
DECLARE_SETTINGSFACT(AISettings, customContext)
