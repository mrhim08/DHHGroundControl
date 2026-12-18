#pragma once

#include "UnitTest.h"

class TitanUpdaterTest : public UnitTest
{
    Q_OBJECT

private slots:
    void _commitsAreRead();
    void _stableReleaseIsJudgedByVersion();
    void _developmentReleaseIsJudgedByCommit();
    void _platformAssetIsFound();

    // Phase 8: repository flag, asset prefix, download allowlist, mandatory digest, version
    void _sourceUrlFollowsRepositoryFlag();
    void _assetNameUsesAppName();
    void _downloadUrlAllowlist_data();
    void _downloadUrlAllowlist();
    void _windowsAssetWithoutDigestIsNotInstallable();
    void _windowsMalformedDigestIsNotInstallable_data();
    void _windowsMalformedDigestIsNotInstallable();
    void _droppedAssetReportsItsReason_data();
    void _droppedAssetReportsItsReason();
    void _describeVersionIsOlderThanLaterTag();

    // Development channel exists only when the build's update repository is the Titan or the DHH one
    void _developmentChannelAvailableFollowsRepository();
    void _storedDevelopmentChannelIsIgnoredWithoutDevelopmentChannel();
    void _setDevelopmentChannelIsRefusedWithoutDevelopmentChannel();
    void _developmentChannelIsOfferedOnlyForTitanAndDhhRepositories_data();
    void _developmentChannelIsOfferedOnlyForTitanAndDhhRepositories();

    // QGCVersionCheck does not run in a build that has an update repository
    void _versionCheckIsSuppressedForAnyUpdateRepository_data();
    void _versionCheckIsSuppressedForAnyUpdateRepository();
    void _versionCheckIsSuppressedForThisBuild();
};
