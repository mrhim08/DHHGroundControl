#pragma once

#include <QtCore/QString>
#include <QtCore/QTemporaryDir>

#include "LegacyDataMigration.h"
#include "UnitTest.h"

class FakeSecretBackend;

/// Daily -> Stable first-run migration (AC2-AC5, G1, G2) and the mobile save-folder helper (AC6)
class LegacyDataMigrationTest : public UnitTest
{
    Q_OBJECT

private slots:
    void init() override;

    void _copyWithoutAiKeysIsByteIdenticalAndWritesMarker();
    void _aiKeysMoveToStoreAndNeverReachNewIni();
    void _failedMarkerWriteLeavesNoMarkerAndNextRunRecovers();
    void _markerNotWrittenWhenRenameFails();
    void _noAiKeysAndUnavailableStoreStillMigrates();
    void _settingsFileBackendCopiesIniAndWritesNothingToBackend();
    void _pendingKeepsStrayNewIniAsPreMigration();
    void _noKeyValueInLogs();
    void _markerWithoutOldIni();
    void _partialKeyMoveKeepsOnlyTheUnmovedKeyInNewIni();
    void _secondRunChangesNothing();
    void _existingMarkerBlocksMigration();
    void _missingDestinationDirectoryFailsWithoutMarkerAndNextRunRecovers();
    void _staleTmpFileIsRemovedAndReplaced();
    void _strayNewIniIsKeptAsPreMigration_data();
    void _strayNewIniIsKeptAsPreMigration();
    void _keyAlreadyInStoreIsNotOverwritten_data();
    void _keyAlreadyInStoreIsNotOverwritten();
    void _unusableStoreStillCopiesIniAndMovesKeysOutOfOldIni_data();
    void _unusableStoreStillCopiesIniAndMovesKeysOutOfOldIni();
    void _pendingKeysStayInOldIniWhenCopyFails();
    void _failedMarkerWriteKeepsPendingKeysInOldIni();
    void _unstrippableOldIniStillMigratesAndLogs();
    void _pendingKeyInNewIniIsPickedUpByAISecretsOnALaterStart();
    void _noOldIniDoesNothing_data();
    void _noOldIniDoesNothing();
    void _noOldIniCreatesMissingMarkerDirectory();
    void _noOldIniWithUnwritableMarkerLocationStillReportsNothingToMigrate();
    void _stableFirstThenDailyNeverImports();

    void _savePathFolderPrefersExistingDailyDirectory_data();
    void _savePathFolderPrefersExistingDailyDirectory();

    void _mapCacheDirSharesDailyCacheWhenItExists_data();
    void _mapCacheDirSharesDailyCacheWhenItExists();

    void _savePathRootIsTheParentFolder_data();
    void _savePathRootIsTheParentFolder();

private:
    /// Daily INI with plain settings, and the two AI keys when \a withAiKeys
    void _seedOldIni(bool withAiKeys) const;
    LegacyDataMigration::Result _migrate(FakeSecretBackend& backend) const;

    QTemporaryDir _dir;
    QString _work;
    LegacyDataMigration::Paths _paths;
};
