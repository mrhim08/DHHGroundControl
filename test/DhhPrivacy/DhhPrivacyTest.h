#pragma once

#include <QtCore/QtLogging>
#include <QtCore/QVariant>

#include "UnitTest.h"

/// The DHH build sends no analytics: the executable holds no PostHog address or key, and starting the statistics opens
/// no network access, writes no install id and hooks no log handler
class DhhPrivacyTest : public UnitTest
{
    Q_OBJECT

private slots:
    void initTestCase() override;
    void cleanupTestCase() override;

    void _executableHoldsNoPostHogHostOrKey();
    void _scannerFindsEachNeedleInBothEncodings_data();
    void _scannerFindsEachNeedleInBothEncodings();
    void _startOpensNoNetworkAccess();
    void _startWritesNoInstallId();
    void _startLeavesTheMessageHandlerAlone();
    void _aFlightSummaryStillReachesTheUser();
    void _generalSettingsPageOffersNoUsageStatistics();

private:
    QVariant _usageStatisticsBefore;
    QtMessageHandler _handlerBefore = nullptr;
    QtMessageHandler _handlerAfter = nullptr;
    bool _installIdWritten = false;
};
