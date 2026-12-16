#pragma once

#include "UnitTest.h"

/// Tests the mapping from MockLink's running vehicle counter to a MAVLink system id.
/// The counter only ever grows, but the system id is a uint8_t that must never collide with
/// the GCS (255) or be 0, so the mapping wraps inside 128..254.
/// Calls the private MockLink::_systemIdForCounter directly (friend), no MockLink is created.
class MockLinkSystemIdTest : public UnitTest
{
    Q_OBJECT

private slots:
    void _systemIdForCounter_test_data();
    void _systemIdForCounter_test();
    void _systemIdStaysInVehicleRange_test();
};
