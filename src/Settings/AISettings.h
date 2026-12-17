#pragma once

#include <memory>

#include <QtQmlIntegration/QtQmlIntegration>

#include "SettingsGroup.h"

class AISecrets;

Q_MOC_INCLUDE("AISecrets.h")

class AISettings : public SettingsGroup
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("")
public:
    AISettings(QObject* parent = nullptr);
    ~AISettings() override;

    DEFINE_SETTING_NAME_GROUP()

    DEFINE_SETTINGFACT(enableTextToSpeech)
    DEFINE_SETTINGFACT(confirmDangerousCommands)
    DEFINE_SETTINGFACT(includeVehicleState)
    DEFINE_SETTINGFACT(customContext)

    Q_PROPERTY(AISecrets* secrets READ secrets CONSTANT)

    AISecrets* secrets() const { return _secrets.get(); }

private:
    std::unique_ptr<AISecrets> _secrets;
};
