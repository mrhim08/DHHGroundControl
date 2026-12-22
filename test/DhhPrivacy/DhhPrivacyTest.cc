#include "DhhPrivacyTest.h"

#include <algorithm>

#include <QtCore/QBuffer>
#include <QtCore/QCoreApplication>
#include <QtCore/QFile>
#include <QtCore/QSettings>
#include <QtCore/QStringList>
#include <QtNetwork/QNetworkAccessManager>
#include <QtTest/QSignalSpy>

#include "AppSettings.h"
#include "Fact.h"
#include "FlightTracker.h"
#include "SettingsManager.h"
#include "TitanAnalytics.h"

namespace {

constexpr qsizetype kExeChunkBytes = 4 * 1024 * 1024;
constexpr qsizetype kControlChunkBytes = 64;
constexpr qsizetype kTokenChars = 20;
// One byte short of the longest needle (the prefix and the token characters in UTF-16), so a needle split by a chunk
// boundary is whole in the next buffer
constexpr qsizetype kOverlapBytes = 2 * (4 + kTokenChars) - 1;

enum Hit : int
{
    HostAscii = 1,
    HostUtf16 = 2,
    TokenAscii = 4,
    TokenUtf16 = 8,
};

// The needles are built here, backwards, so that this executable, which is what gets scanned, does not contain them
QByteArray reversed(const char* text)
{
    QByteArray bytes(text);
    std::reverse(bytes.begin(), bytes.end());
    return bytes;
}

QByteArray utf16le(const QByteArray& ascii)
{
    QByteArray bytes;
    bytes.reserve(ascii.size() * 2);
    for (const char c : ascii) {
        bytes.append(c);
        bytes.append('\0');
    }
    return bytes;
}

QByteArray hostNeedle()
{
    return reversed("moc.gohtsop.i");
}

QByteArray tokenPrefix()
{
    return reversed("_chp");
}

QByteArray tokenNeedle(qsizetype tokenChars = kTokenChars)
{
    return tokenPrefix() + QByteArray("aZ09").repeated(tokenChars / 4 + 1).left(tokenChars);
}

bool isTokenChar(char c)
{
    return ((c >= '0') && (c <= '9')) || ((c >= 'A') && (c <= 'Z')) || ((c >= 'a') && (c <= 'z'));
}

/// The project-token prefix followed by kTokenChars token characters, one byte (\a step 1) or two (UTF-16LE) each
bool hasToken(const QByteArray& buffer, qsizetype step)
{
    const QByteArray prefix = (step == 1) ? tokenPrefix() : utf16le(tokenPrefix());
    qsizetype from = 0;
    while ((from = buffer.indexOf(prefix, from)) >= 0) {
        const qsizetype start = from + prefix.size();
        bool allTokenChars = (start + (kTokenChars * step)) <= buffer.size();
        for (qsizetype i = 0; allTokenChars && (i < kTokenChars); ++i) {
            const qsizetype at = start + (i * step);
            allTokenChars = isTokenChar(buffer.at(at)) && ((step == 1) || (buffer.at(at + 1) == '\0'));
        }
        if (allTokenChars) {
            return true;
        }
        ++from;
    }
    return false;
}

struct ScanResult
{
    int hits = 0;
    qint64 bytesRead = 0;
};

/// Reads \a device in chunks, each scanned with the end of the one before, so that a needle across a boundary is found
ScanResult scan(QIODevice& device, qsizetype chunkBytes)
{
    const QByteArray host = hostNeedle();
    const QByteArray host16 = utf16le(host);

    ScanResult result;
    QByteArray buffer;
    while (!device.atEnd()) {
        const QByteArray chunk = device.read(chunkBytes);
        if (chunk.isEmpty()) {
            break;
        }
        result.bytesRead += chunk.size();
        buffer.append(chunk);

        if (buffer.contains(host)) {
            result.hits |= HostAscii;
        }
        if (buffer.contains(host16)) {
            result.hits |= HostUtf16;
        }
        if (hasToken(buffer, 1)) {
            result.hits |= TokenAscii;
        }
        if (hasToken(buffer, 2)) {
            result.hits |= TokenUtf16;
        }
        buffer = buffer.last(std::min(kOverlapBytes, buffer.size()));
    }
    return result;
}

QStringList hitNames(int hits)
{
    QStringList names;
    if (hits & HostAscii) {
        names.append(QStringLiteral("host ASCII"));
    }
    if (hits & HostUtf16) {
        names.append(QStringLiteral("host UTF-16LE"));
    }
    if (hits & TokenAscii) {
        names.append(QStringLiteral("token ASCII"));
    }
    if (hits & TokenUtf16) {
        names.append(QStringLiteral("token UTF-16LE"));
    }
    return names;
}

QtMessageHandler currentMessageHandler()
{
    const QtMessageHandler current = qInstallMessageHandler(nullptr);
    (void) qInstallMessageHandler(current);
    return current;
}

QString installIdKey()
{
    return QStringLiteral("TitanAnalytics/installId");
}

Fact* usageStatistics()
{
    return SettingsManager::instance()->appSettings()->sendUsageStatistics();
}

}  // namespace

void DhhPrivacyTest::initTestCase()
{
    UnitTest::initTestCase();

    // The unit tests use their own QSettings file (QGCApplication.cc: the app name carries "_unittest_<test>" and the
    // settings are cleared), but the statistics default to on, so they are switched off before start() can see them
    _usageStatisticsBefore = usageStatistics()->rawValue();
    usageStatistics()->setRawValue(false);
    QVERIFY(!usageStatistics()->rawValue().toBool());

    {
        QSettings settings;
        settings.remove(installIdKey());
        settings.sync();
        QVERIFY(!settings.contains(installIdKey()));
    }

    // UnitTest::init() clears the settings and may swap the log handler before each test, so what start() did to them
    // is read here, right around the call
    _handlerBefore = currentMessageHandler();
    TitanAnalytics::instance()->start();
    _handlerAfter = currentMessageHandler();

    QSettings settings;
    settings.sync();
    _installIdWritten = settings.contains(installIdKey());
}

void DhhPrivacyTest::cleanupTestCase()
{
    // Put the setting back only when no sender exists to be woken by it
    if (TitanAnalytics::instance()->findChildren<QNetworkAccessManager*>().isEmpty()) {
        usageStatistics()->setRawValue(_usageStatisticsBefore);
    }
    UnitTest::cleanupTestCase();
}

void DhhPrivacyTest::_executableHoldsNoPostHogHostOrKey()
{
    QFile exe(QCoreApplication::applicationFilePath());
    QVERIFY2(exe.open(QIODevice::ReadOnly), qPrintable(exe.errorString()));

    const ScanResult result = scan(exe, kExeChunkBytes);

    QCOMPARE(result.bytesRead, exe.size());
    QVERIFY(result.bytesRead > 0);
    QVERIFY2(result.hits == 0, qPrintable(QStringLiteral("the executable holds: ") + hitNames(result.hits).join(", ")));
}

void DhhPrivacyTest::_scannerFindsEachNeedleInBothEncodings_data()
{
    QTest::addColumn<QByteArray>("needle");
    QTest::addColumn<qsizetype>("offset");
    QTest::addColumn<int>("expectedHits");

    const QByteArray host = hostNeedle();
    const QByteArray token = tokenNeedle();
    const qsizetype acrossHost = kControlChunkBytes - (host.size() / 2);
    const qsizetype acrossToken = kControlChunkBytes - (token.size() / 2);

    QTest::newRow("host ASCII") << host << qsizetype(0) << int(HostAscii);
    QTest::newRow("host ASCII across a chunk boundary") << host << acrossHost << int(HostAscii);
    QTest::newRow("host UTF-16LE") << utf16le(host) << qsizetype(0) << int(HostUtf16);
    QTest::newRow("host UTF-16LE across a chunk boundary")
        << utf16le(host) << (kControlChunkBytes - host.size()) << int(HostUtf16);
    QTest::newRow("token ASCII") << token << qsizetype(0) << int(TokenAscii);
    QTest::newRow("token ASCII across a chunk boundary") << token << acrossToken << int(TokenAscii);
    QTest::newRow("token UTF-16LE") << utf16le(token) << qsizetype(0) << int(TokenUtf16);
    QTest::newRow("token UTF-16LE across a chunk boundary")
        << utf16le(token) << (kControlChunkBytes - token.size()) << int(TokenUtf16);
    QTest::newRow("a token too short") << tokenNeedle(kTokenChars - 1) << qsizetype(0) << 0;
    QTest::newRow("a host missing its last character") << host.chopped(1) << acrossHost << 0;
    QTest::newRow("no needle") << QByteArray(3 * kControlChunkBytes, '-') << qsizetype(0) << 0;
}

void DhhPrivacyTest::_scannerFindsEachNeedleInBothEncodings()
{
    QFETCH(QByteArray, needle);
    QFETCH(qsizetype, offset);
    QFETCH(int, expectedHits);

    QByteArray data(offset, '-');
    data.append(needle);
    data.append(QByteArray(2 * kControlChunkBytes, '-'));
    QBuffer device(&data);
    QVERIFY(device.open(QIODevice::ReadOnly));

    const ScanResult result = scan(device, kControlChunkBytes);

    QCOMPARE(result.bytesRead, qint64(data.size()));
    QCOMPARE(hitNames(result.hits), hitNames(expectedHits));
}

void DhhPrivacyTest::_startOpensNoNetworkAccess()
{
    QCOMPARE(TitanAnalytics::instance()->findChildren<QNetworkAccessManager*>().size(), 0);
}

void DhhPrivacyTest::_startWritesNoInstallId()
{
    QVERIFY2(!_installIdWritten, "start() stored an install id");
}

void DhhPrivacyTest::_startLeavesTheMessageHandlerAlone()
{
    QVERIFY2(_handlerAfter == _handlerBefore, qPrintable(QStringLiteral("handler before start() %1, after %2")
                                                             .arg(reinterpret_cast<quintptr>(_handlerBefore))
                                                             .arg(reinterpret_cast<quintptr>(_handlerAfter))));
}

void DhhPrivacyTest::_aFlightSummaryStillReachesTheUser()
{
    FlightTracker* const tracker = TitanAnalytics::instance()->findChild<FlightTracker*>();
    QVERIFY(tracker);

    QSignalSpy spy(TitanAnalytics::instance(), &TitanAnalytics::flightSummary);
    QVERIFY(spy.isValid());

    QVariantMap distance;
    distance.insert(QStringLiteral("label"), QStringLiteral("Distance"));
    distance.insert(QStringLiteral("value"), QStringLiteral("3.77 km"));
    const QVariantList lines{distance};
    const QString title = QStringLiteral("Flight Summary");

    emit tracker->summaryReady(title, lines);

    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.at(0).at(0).toString(), title);
    QCOMPARE(spy.at(0).at(1).toList(), lines);
}

void DhhPrivacyTest::_generalSettingsPageOffersNoUsageStatistics()
{
    QFile page(QStringLiteral(":/qml/QGroundControl/AppSettings/GeneralSettings.qml"));
    QVERIFY2(page.open(QIODevice::ReadOnly), qPrintable(page.errorString()));
    const QString text = QString::fromUtf8(page.readAll());

    // A page that did not load would also lack the setting, so a setting that stays must be found first
    QVERIFY(!text.isEmpty());
    QVERIFY(text.contains(QStringLiteral("qLocaleLanguage")));

    QVERIFY2(!text.contains(QStringLiteral("sendUsageStatistics")), "the page still offers sendUsageStatistics");
    QVERIFY2(!text.contains(QStringLiteral("Usage Statistics")), "the page still has the Usage Statistics group");
}

UT_REGISTER_TEST(DhhPrivacyTest, TestLabel::Unit)
