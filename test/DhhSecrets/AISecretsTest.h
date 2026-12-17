#pragma once

#include <memory>

#include <QtCore/QString>
#include <QtCore/QTemporaryDir>

#include "UnitTest.h"

class AISecrets;
class FakeSecretBackend;
class QSettings;

class AISecretsTest : public UnitTest
{
    Q_OBJECT

private slots:
    void init() override;
    void cleanup() override;

    void _constructionMigratesBothKeysOutOfTheIni();
    void _constructionWithFailingBackendKeepsIniKeysUsable_data();
    void _constructionWithFailingBackendKeepsIniKeysUsable();
    void _constructionWithNoKeysIsEmptyAndNotPending();

    void _setClaudeKeyStoresInBackendEmitsOnceAndWritesNothingToIni();
    void _setClaudeKeyRefusedByBackendReturnsFalseAndChangesNothing();
    void _clearClaudeKeyRemovesKeyAndEmitsOnce();
    void _setAndClearGroqKeyWorkAndNeverEmitClaudeSignal();
    void _clearClaudeKeyNeverEmitsGroqSignal();

    void _setClaudeKeyWithEmptyStringBehavesAsClear();
    void _setClaudeKeyTrimsLeadingAndTrailingWhitespace_data();
    void _setClaudeKeyTrimsLeadingAndTrailingWhitespace();
    void _setGroqKeyTrimsWhitespaceAndEmptyBehavesAsClear();

    void _storeKindAndStoredInSettingsFileReflectTheBackend();
    void _qmlCannotReadAKey();

    void _keySavedWhilePendingIsTheKeyTheNextStartUses();
    void _setKeyWhilePendingRestoresIniCopyWhenBackendWriteFails();
    void _clearKeyWhilePendingWhenIniCannotBeChangedReturnsFalseAndChangesNothing_data();
    void _clearKeyWhilePendingWhenIniCannotBeChangedReturnsFalseAndChangesNothing();
    void _clearKeyWhenBackendRemoveFailsReturnsFalseAndKeepsKey_data();
    void _clearKeyWhenBackendRemoveFailsReturnsFalseAndKeepsKey();
    void _setKeyWhilePendingWithWorkingBackendRemovesIniCopyAndEndsPending();
    void _clearKeyWhilePendingRemovesIniCopyToo();
    void _oneKeyMigratesWhileTheOtherStaysPendingInTheIni();
    void _clearKeyWhenNothingIsStoredSucceedsWithoutSignal();
    void _secondAISecretsOnSameBackendDoesNotMigrateAgain();

    void _plainBackendKeepsKeysInTheIni();
    void _defaultBackendUnderUnitTestsIsMemory();

private:
    /// Builds AISecrets on the temp settings file with \a fake; the test keeps a pointer to the fake it handed over
    std::unique_ptr<AISecrets> _make(std::unique_ptr<FakeSecretBackend> fake);
    bool _iniContains(const QString& key) const;  ///< checks what is on disk, through a fresh QSettings
    QString _iniValue(const QString& key) const;

    QTemporaryDir _dir;
    QString _iniPath;
    std::unique_ptr<QSettings> _settings;
};
