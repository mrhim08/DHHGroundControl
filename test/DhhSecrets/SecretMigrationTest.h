#pragma once

#include <memory>

#include <QtCore/QString>
#include <QtCore/QTemporaryDir>

#include "UnitTest.h"

class QSettings;

class SecretMigrationTest : public UnitTest
{
    Q_OBJECT

private slots:
    void init() override;
    void cleanup() override;

    void _successMovesValueAndPersistsRemoval();
    void _failedWriteIsPendingAndKeepsSettingsValue();
    void _corruptedReadBackIsPendingAndKeepsSettingsValue();
    void _failedReadBackIsPendingAndKeepsSettingsValue();
    void _unavailableBackendIsPendingWithoutWriteAttempt();
    void _absentOrEmptySettingsValueIsNotNeeded_data();
    void _absentOrEmptySettingsValueIsNotNeeded();
    void _existingBackendValueIsKeptAndSettingsCopyRemoved_data();
    void _existingBackendValueIsKeptAndSettingsCopyRemoved();
    void _existingBackendValueWithFailedSettingsRemovalIsPendingAndUntouched();
    void _unreadableBackendIsPendingWithoutWriteAttempt();
    void _plainBackendKeepsKey();
    void _otherKeysInGroupAreUntouched();
    void _unusualValuesRoundTripExactly_data();
    void _unusualValuesRoundTripExactly();
    void _readOnlyIniMakesSettingsRemovalFail();
    void _failedSettingsRemovalAfterVerifiedCopyIsPendingWithoutLoss();

private:
    QString _iniValue(const QString& name) const;  ///< read through a fresh QSettings on the same file

    QTemporaryDir _dir;
    QString _iniPath;
    std::unique_ptr<QSettings> _settings;
};
