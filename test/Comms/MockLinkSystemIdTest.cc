#include "MockLinkSystemIdTest.h"

#include <climits>

#include "MockLink.h"

namespace {

constexpr int kFirstId = 128;
constexpr int kLastId = 254;  // 255 is the GCS system id

}  // namespace

void MockLinkSystemIdTest::_systemIdForCounter_test_data()
{
    QTest::addColumn<int>("counter");
    QTest::addColumn<int>("expectedSystemId");

    QTest::newRow("first vehicle") << 128 << 128;
    QTest::newRow("second vehicle") << 129 << 129;
    QTest::newRow("last valid id") << 254 << 254;
    QTest::newRow("255 would collide with GCS") << 255 << 128;
    QTest::newRow("256 would truncate to 0") << 256 << 129;
    QTest::newRow("second lap start") << 255 + 127 << 128;
    QTest::newRow("second lap end") << 255 + 126 << 254;
    QTest::newRow("third lap start") << 255 + 127 * 2 << 128;
    QTest::newRow("very large counter") << INT_MAX << 134;  // (INT_MAX - 128) % 127 + 128
}

void MockLinkSystemIdTest::_systemIdForCounter_test()
{
    QFETCH(int, counter);
    QFETCH(int, expectedSystemId);

    QCOMPARE(MockLink::_systemIdForCounter(counter), expectedSystemId);
}

void MockLinkSystemIdTest::_systemIdStaysInVehicleRange_test()
{
    // Walk several laps: every id must be a valid vehicle id (never 0, never the GCS id 255)
    for (int counter = kFirstId; counter < kFirstId + 127 * 5; ++counter) {
        const int systemId = MockLink::_systemIdForCounter(counter);
        QVERIFY2(systemId >= kFirstId && systemId <= kLastId,
                 qPrintable(QStringLiteral("counter %1 mapped to out-of-range system id %2").arg(counter).arg(systemId)));
    }
}

UT_REGISTER_TEST(MockLinkSystemIdTest, TestLabel::Unit, TestLabel::Comms)
