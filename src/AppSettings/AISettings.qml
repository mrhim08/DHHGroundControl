import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import QGroundControl
import QGroundControl.Controls
import QGroundControl.FactControls

SettingsPage {
    QGCPalette { id: qgcPal }

    property var _settingsManager:          QGroundControl.settingsManager
    property var _aiSettings:               _settingsManager.aiSettings
    property var _secrets:                  _aiSettings.secrets
    property Fact _enableTextToSpeech:      _aiSettings.enableTextToSpeech
    property Fact _confirmDangerousCommands: _aiSettings.confirmDangerousCommands
    property Fact _includeVehicleState:     _aiSettings.includeVehicleState
    property Fact _customContext:           _aiSettings.customContext

    SettingsGroupLayout {
        Layout.fillWidth: true
        heading: qsTr("Claude API Configuration")
        visible: sectionFilter === -1 || sectionFilter === 0

        RowLayout {
            Layout.fillWidth:   true
            spacing:            ScreenTools.defaultFontPixelWidth

            QGCLabel { text: qsTr("API Key") }

            QGCTextField {
                id:                     claudeKeyField
                Layout.fillWidth:       true
                Layout.preferredWidth:  ScreenTools.defaultFontPixelWidth * 40
                echoMode:               TextInput.Password
                placeholderText:        _secrets.hasClaudeKey ? qsTr("A key is saved. Type a new one to replace it") : qsTr("Enter your Claude API key")
            }

            QGCButton {
                text:       qsTr("Save")
                enabled:    claudeKeyField.text.trim().length > 0
                onClicked: {
                    claudeKeyError.visible = !_secrets.setClaudeKey(claudeKeyField.text)
                    if (!claudeKeyError.visible) {
                        claudeKeyField.text = ""
                    }
                }
            }

            QGCButton {
                text:       qsTr("Remove")
                enabled:    _secrets.hasClaudeKey
                onClicked:  claudeKeyError.visible = !_secrets.clearClaudeKey()
            }
        }

        QGCLabel {
            Layout.fillWidth:   true
            text:               _secrets.hasClaudeKey ? qsTr("A key is saved.") : qsTr("No key is saved.")
            font.pointSize:     ScreenTools.smallFontPointSize
            color:              qgcPal.text
        }

        QGCLabel {
            id:                 claudeKeyError
            Layout.fillWidth:   true
            visible:            false
            text:               qsTr("The key could not be saved or removed.")
            wrapMode:           Text.WordWrap
            font.pointSize:     ScreenTools.smallFontPointSize
            color:              qgcPal.colorRed
        }

        QGCLabel {
            Layout.fillWidth:   true
            visible:            _secrets.storedInSettingsFile || _secrets.migrationPending
            text:               _secrets.storedInSettingsFile ? qsTr("Stored in the settings file (this platform has no key store here)")
                                                              : qsTr("The key is still in the settings file: the secure store could not be used")
            wrapMode:           Text.WordWrap
            font.pointSize:     ScreenTools.smallFontPointSize
            color:              qgcPal.text
        }
        QGCLabel {
            Layout.fillWidth:   true
            text:               qsTr("Get your API key from console.anthropic.com")
            wrapMode:           Text.WordWrap
            font.pointSize:     ScreenTools.smallFontPointSize
            color:              qgcPal.text
        }
    }

    SettingsGroupLayout {
        Layout.fillWidth: true
        heading: qsTr("Voice Input (Whisper)")
        visible: sectionFilter === -1 || sectionFilter === 1

        RowLayout {
            Layout.fillWidth:   true
            spacing:            ScreenTools.defaultFontPixelWidth

            QGCLabel { text: qsTr("Groq API Key") }

            QGCTextField {
                id:                     groqKeyField
                Layout.fillWidth:       true
                Layout.preferredWidth:  ScreenTools.defaultFontPixelWidth * 40
                echoMode:               TextInput.Password
                placeholderText:        _secrets.hasGroqKey ? qsTr("A key is saved. Type a new one to replace it") : qsTr("Enter your Groq API key for voice input")
            }

            QGCButton {
                text:       qsTr("Save")
                enabled:    groqKeyField.text.trim().length > 0
                onClicked: {
                    groqKeyError.visible = !_secrets.setGroqKey(groqKeyField.text)
                    if (!groqKeyError.visible) {
                        groqKeyField.text = ""
                    }
                }
            }

            QGCButton {
                text:       qsTr("Remove")
                enabled:    _secrets.hasGroqKey
                onClicked:  groqKeyError.visible = !_secrets.clearGroqKey()
            }
        }

        QGCLabel {
            Layout.fillWidth:   true
            text:               _secrets.hasGroqKey ? qsTr("A key is saved.") : qsTr("No key is saved.")
            font.pointSize:     ScreenTools.smallFontPointSize
            color:              qgcPal.text
        }

        QGCLabel {
            id:                 groqKeyError
            Layout.fillWidth:   true
            visible:            false
            text:               qsTr("The key could not be saved or removed.")
            wrapMode:           Text.WordWrap
            font.pointSize:     ScreenTools.smallFontPointSize
            color:              qgcPal.colorRed
        }

        QGCLabel {
            Layout.fillWidth:   true
            visible:            _secrets.storedInSettingsFile || _secrets.migrationPending
            text:               _secrets.storedInSettingsFile ? qsTr("Stored in the settings file (this platform has no key store here)")
                                                              : qsTr("The key is still in the settings file: the secure store could not be used")
            wrapMode:           Text.WordWrap
            font.pointSize:     ScreenTools.smallFontPointSize
            color:              qgcPal.text
        }
        QGCLabel {
            Layout.fillWidth:   true
            text:               qsTr("Get your free API key from console.groq.com. Required for voice commands.")
            wrapMode:           Text.WordWrap
            font.pointSize:     ScreenTools.smallFontPointSize
            color:              qgcPal.text
        }

        FactCheckBoxSlider {
            Layout.fillWidth:   true
            text:               qsTr("Enable Text-to-Speech response")
            fact:               _enableTextToSpeech
            visible:            _enableTextToSpeech.visible
        }

        QGCLabel {
            Layout.fillWidth:   true
            text:               qsTr("When enabled, DHH AI will speak responses aloud.")
            wrapMode:           Text.WordWrap
            font.pointSize:     ScreenTools.smallFontPointSize
            color:              qgcPal.text
        }
    }

    SettingsGroupLayout {
        Layout.fillWidth: true
        heading: qsTr("Safety Settings")
        visible: sectionFilter === -1 || sectionFilter === 2

        FactCheckBoxSlider {
            Layout.fillWidth:   true
            text:               qsTr("Require confirmation for dangerous commands")
            fact:               _confirmDangerousCommands
            visible:            _confirmDangerousCommands.visible
        }

        QGCLabel {
            Layout.fillWidth:   true
            text:               qsTr("When enabled, commands like arm, takeoff, and emergency stop will require manual confirmation before execution.")
            wrapMode:           Text.WordWrap
            font.pointSize:     ScreenTools.smallFontPointSize
            color:              qgcPal.text
        }
    }

    SettingsGroupLayout {
        Layout.fillWidth: true
        heading: qsTr("AI Context")
        visible: sectionFilter === -1 || sectionFilter === 3

        FactCheckBoxSlider {
            Layout.fillWidth:   true
            text:               qsTr("Include vehicle state in AI context")
            fact:               _includeVehicleState
            visible:            _includeVehicleState.visible
        }

        QGCLabel {
            Layout.fillWidth:   true
            text:               qsTr("When enabled, the AI will receive current vehicle information (position, altitude, armed state, etc.) to provide context-aware responses.")
            wrapMode:           Text.WordWrap
            font.pointSize:     ScreenTools.smallFontPointSize
            color:              qgcPal.text
        }
    }

    SettingsGroupLayout {
        Layout.fillWidth: true
        heading: qsTr("Usage Tips")
        visible: sectionFilter === -1 || sectionFilter === 4

        QGCLabel {
            Layout.fillWidth:   true
            text:               qsTr("Example questions you can ask:")
            wrapMode:           Text.WordWrap
            font.bold:          true
        }

        QGCLabel {
            Layout.fillWidth:   true
            text:               qsTr("- \"What is my battery status?\"\n- \"Explain this warning\"\n- \"Show the value of parameter X\"\n- \"How far am I from home?\"")
            wrapMode:           Text.WordWrap
            font.pointSize:     ScreenTools.smallFontPointSize
        }
    }

    SettingsGroupLayout {
        Layout.fillWidth: true
        heading: qsTr("Custom AI Context")
        visible: sectionFilter === -1 || sectionFilter === 5

        QGCLabel {
            Layout.fillWidth:   true
            text:               qsTr("Provide additional context to the AI such as ArduPilot parameter documentation, MAVLink references, or custom instructions. This will be included in every AI request.")
            wrapMode:           Text.WordWrap
            font.pointSize:     ScreenTools.smallFontPointSize
            color:              qgcPal.text
        }

        Rectangle {
            Layout.fillWidth:   true
            Layout.preferredHeight: ScreenTools.defaultFontPixelHeight * 15
            color:              qgcPal.windowShade
            radius:             ScreenTools.defaultFontPixelWidth / 4
            border.color:       customContextArea.activeFocus ? qgcPal.text : "transparent"
            border.width:       1

            ScrollView {
                anchors.fill:       parent
                anchors.margins:    ScreenTools.defaultFontPixelWidth / 2

                TextArea {
                    id:                 customContextArea
                    text:               _customContext.rawValue
                    wrapMode:           TextEdit.Wrap
                    color:              qgcPal.text
                    selectionColor:     qgcPal.textHighlight
                    selectedTextColor:  qgcPal.textHighlightForeground
                    font.family:        ScreenTools.fixedFontFamily
                    font.pointSize:     ScreenTools.smallFontPointSize
                    placeholderText:    qsTr("Paste ArduPilot documentation, parameter lists, or custom instructions here...")
                    placeholderTextColor: Qt.rgba(qgcPal.text.r, qgcPal.text.g, qgcPal.text.b, 0.5)
                    background:         null

                    onTextChanged: {
                        if (text !== _customContext.rawValue) {
                            _customContext.rawValue = text
                        }
                    }
                }
            }
        }

        QGCLabel {
            Layout.fillWidth:   true
            text:               qsTr("Character count: %1").arg(_customContext.rawValue.length)
            font.pointSize:     ScreenTools.smallFontPointSize
            color:              qgcPal.text
        }
    }
}
