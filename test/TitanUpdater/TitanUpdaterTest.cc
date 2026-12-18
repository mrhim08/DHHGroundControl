#include "TitanUpdaterTest.h"

#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QSettings>
#include <QtTest/QSignalSpy>

#include "QGCVersionCheck.h"
#include "TitanUpdater.h"
#include "UpdateRepository.h"
#include "qgc_version.h"

// DHH_UPDATE_REPOSITORY is the build's update repository ("owner/name", a string literal), set by the
// DHH_UPDATE_REPOSITORY CMake option on the app target
#ifndef DHH_UPDATE_REPOSITORY
#error "DHH_UPDATE_REPOSITORY must be defined on the app target"
#endif
#define TITAN_TEST_REPOSITORY DHH_UPDATE_REPOSITORY
namespace {

/// A one-asset release whose browser_download_url and digest are given; an empty digest leaves the field out
QByteArray releaseWithAsset(const QString& assetName, const QString& url, const QString& digest)
{
    QJsonObject asset{{QStringLiteral("name"), assetName},
                      {QStringLiteral("size"), 1234},
                      {QStringLiteral("browser_download_url"), url}};
    if (!digest.isEmpty()) {
        asset.insert(QStringLiteral("digest"), digest);
    }
    const QJsonObject root{{QStringLiteral("tag_name"), QStringLiteral("v2.0.0")},
                           {QStringLiteral("html_url"), QStringLiteral("https://github.com/x/y/releases/tag/v2.0.0")},
                           {QStringLiteral("assets"), QJsonArray{asset}}};
    return QJsonDocument(root).toJson(QJsonDocument::Compact);
}

const QString kTitanRepo = QStringLiteral("Titan-Dynamics/TitanGroundControl");
const QString kDhhRepo = QStringLiteral("mrhim08/DHHGroundControl");

/// The repositories that publish the rolling "dev" release
bool publishesDevRelease(const QString& repository)
{
    return repository == kTitanRepo || repository == kDhhRepo;
}

const QString kSettingsGroup = QStringLiteral("TitanUpdater");
const QString kChannelKey = QStringLiteral("channel");

/// Saves the stored channel on construction and puts it back on destruction, so a failing QCOMPARE cannot
/// leave the test's value in the settings
class ChannelSettingGuard
{
public:
    ChannelSettingGuard()
    {
        QSettings settings;
        settings.beginGroup(kSettingsGroup);
        _hadValue = settings.contains(kChannelKey);
        _value = settings.value(kChannelKey);
    }

    ~ChannelSettingGuard()
    {
        QSettings settings;
        settings.beginGroup(kSettingsGroup);
        if (_hadValue) {
            settings.setValue(kChannelKey, _value);
        } else {
            settings.remove(kChannelKey);
        }
    }

    ChannelSettingGuard(const ChannelSettingGuard&) = delete;
    ChannelSettingGuard& operator=(const ChannelSettingGuard&) = delete;

    static void store(int channel)
    {
        QSettings settings;
        settings.beginGroup(kSettingsGroup);
        settings.setValue(kChannelKey, channel);
    }

private:
    bool _hadValue = false;
    QVariant _value;
};

const QString kDigest = QStringLiteral("sha256:00ff00ff00ff00ff00ff00ff00ff00ff00ff00ff00ff00ff00ff00ff00ff00ff");

/// The repository and app name the build is configured with, which the updater's links and asset names follow
const QString kRepo = QLatin1String(TITAN_TEST_REPOSITORY);
const QString kExeAsset = QLatin1String(QGC_APP_NAME "-installer-AMD64.exe");
const QString kDmgAsset = QLatin1String(QGC_APP_NAME ".dmg");
const QString kApkAsset = QLatin1String(QGC_APP_NAME ".apk");

QByteArray release(const QString& tag, const QString& body)
{
    const QString base = QStringLiteral("https://github.com/%1/releases").arg(kRepo);
    return QStringLiteral(
               R"({"tag_name":"%1","html_url":"%3/tag/%1",
        "body":"%2","assets":[
        {"name":"%4","size":1234,
         "browser_download_url":"%3/download/%1/%4",
         "digest":"sha256:00ff00ff00ff00ff00ff00ff00ff00ff00ff00ff00ff00ff00ff00ff00ff00ff"},
        {"name":"%5","size":5678,
         "browser_download_url":"%3/download/%1/%5"}]})")
        .arg(tag, body, base, kExeAsset, kDmgAsset)
        .toUtf8();
}
}  // namespace

void TitanUpdaterTest::_commitsAreRead()
{
    QCOMPARE(TitanUpdater::commitFromVersion(QStringLiteral("v1.0.8-45-gd955cca")), QStringLiteral("d955cca"));
    QCOMPARE(TitanUpdater::commitFromVersion(QStringLiteral("v1.0.9")), QString());
    QCOMPARE(TitanUpdater::commitFromReleaseBody(
                 QStringLiteral("## Development Build\\n**Commit:** D955CCABE1234567890abcdef1234567890abcd\\n")),
             QStringLiteral("d955ccabe1234567890abcdef1234567890abcd"));
    QCOMPARE(TitanUpdater::commitFromReleaseBody(QStringLiteral("No commit here")), QString());
}

void TitanUpdaterTest::_stableReleaseIsJudgedByVersion()
{
    const QString asset = kExeAsset;

    // A development build of 1.0.8 is behind 1.0.9, but not behind 1.0.8 itself
    const TitanUpdater::Release newer =
        TitanUpdater::parseRelease(release(QStringLiteral("v1.0.9"), QString()), TitanUpdater::Stable,
                                   QStringLiteral("v1.0.8-45-gd955cca"), asset);
    QCOMPARE(newer.version, QStringLiteral("v1.0.9"));
    QVERIFY(newer.newer);

    const TitanUpdater::Release same =
        TitanUpdater::parseRelease(release(QStringLiteral("v1.0.8"), QString()), TitanUpdater::Stable,
                                   QStringLiteral("v1.0.8-45-gd955cca"), asset);
    QVERIFY(!same.newer);

    QVERIFY(TitanUpdater::parseRelease("not json", TitanUpdater::Stable, QStringLiteral("v1.0.8"), asset)
                .version.isEmpty());
}

void TitanUpdaterTest::_developmentReleaseIsJudgedByCommit()
{
    const QString asset = kExeAsset;
    const QByteArray dev =
        release(QStringLiteral("dev"), QStringLiteral("**Commit:** d955ccabe1234567890abcdef1234567890abcd"));

    const TitanUpdater::Release running =
        TitanUpdater::parseRelease(dev, TitanUpdater::Development, QStringLiteral("v1.0.8-45-gd955cca"), asset);
    QCOMPARE(running.version, QStringLiteral("dev d955cca"));
    QVERIFY(!running.newer);

    QVERIFY(
        TitanUpdater::parseRelease(dev, TitanUpdater::Development, QStringLiteral("v1.0.8-44-g1234567"), asset).newer);
    // A tagged build has no commit of its own to compare, so the development build counts as newer
    QVERIFY(TitanUpdater::parseRelease(dev, TitanUpdater::Development, QStringLiteral("v1.0.8"), asset).newer);
}

void TitanUpdaterTest::_platformAssetIsFound()
{
    const TitanUpdater::Release found =
        TitanUpdater::parseRelease(release(QStringLiteral("v1.0.9"), QString()), TitanUpdater::Stable,
                                   QStringLiteral("v1.0.8"), kExeAsset);
    QCOMPARE(found.assetSize, qint64(1234));
    QVERIFY(found.assetUrl.endsWith(QStringLiteral("/v1.0.9/") + kExeAsset));
    QCOMPARE(found.sha256.size(), qsizetype(32));

    const TitanUpdater::Release missing =
        TitanUpdater::parseRelease(release(QStringLiteral("v1.0.9"), QString()), TitanUpdater::Stable,
                                   QStringLiteral("v1.0.8"), kApkAsset);
    QVERIFY(missing.assetUrl.isEmpty());

#if defined(Q_OS_WIN) || defined(Q_OS_MACOS)
    QVERIFY(!TitanUpdater::assetNameForPlatform().isEmpty());
#endif
}

void TitanUpdaterTest::_sourceUrlFollowsRepositoryFlag()
{
    // sourceUrl() is non-static; the updater makes no network call until check() runs
    TitanUpdater updater;
    QCOMPARE(updater.sourceUrl(), QStringLiteral("https://github.com/") + QLatin1String(TITAN_TEST_REPOSITORY));
}

void TitanUpdaterTest::_assetNameUsesAppName()
{
    const QString name = TitanUpdater::assetNameForPlatform();
#if defined(Q_OS_WIN) || defined(Q_OS_MACOS) || defined(Q_OS_ANDROID)
    QVERIFY(!name.isEmpty());
#else
    if (name.isEmpty()) {
        QSKIP("This CPU architecture has no release asset");
    }
#endif
    QVERIFY2(name.startsWith(QLatin1String(QGC_APP_NAME) + QLatin1Char('-')) ||
                 name.startsWith(QLatin1String(QGC_APP_NAME) + QLatin1Char('.')),
             qPrintable(QStringLiteral("asset '%1' does not start with the app name '%2'")
                            .arg(name, QLatin1String(QGC_APP_NAME))));
#if defined(Q_OS_WIN)
    QVERIFY(name == QLatin1String(QGC_APP_NAME "-installer-AMD64.exe") ||
            name == QLatin1String(QGC_APP_NAME "-installer-ARM64.exe"));
#endif
}

void TitanUpdaterTest::_downloadUrlAllowlist_data()
{
    QTest::addColumn<QString>("url");
    QTest::addColumn<bool>("accepted");

    const QString repo = QLatin1String(TITAN_TEST_REPOSITORY);
    const QString good = QStringLiteral("https://github.com/%1/releases/download/v2.0.0/a.bin").arg(repo);

    // Keeps today's behavior: the genuine link is taken
    QTest::newRow("genuine release link") << good << true;

    QTest::newRow("plain http") << QString(good).replace(QStringLiteral("https:"), QStringLiteral("http:")) << false;
    QTest::newRow("other host") << QStringLiteral("https://evil.example/%1/releases/download/v2.0.0/a.bin").arg(repo)
                                << false;
    QTest::newRow("host with github.com as a prefix")
        << QStringLiteral("https://github.com.evil.example/%1/releases/download/v2.0.0/a.bin").arg(repo) << false;
    QTest::newRow("github.com as userinfo")
        << QStringLiteral("https://github.com@evil.example/%1/releases/download/v2.0.0/a.bin").arg(repo) << false;
    QTest::newRow("other repository")
        << QStringLiteral("https://github.com/someone/else/releases/download/v2.0.0/a.bin") << false;
    QTest::newRow("repository name with extra suffix")
        << QStringLiteral("https://github.com/%1-evil/releases/download/v2.0.0/a.bin").arg(repo) << false;
    QTest::newRow("not a download path")
        << QStringLiteral("https://github.com/%1/archive/refs/tags/v2.0.0.zip").arg(repo) << false;
    QTest::newRow("empty url") << QString() << false;

    // The path must be exactly /<repo>/releases/download/<tag_name>/<assetName>, with no dot-segment or encoding
    const QString base = QStringLiteral("https://github.com/%1/releases/download").arg(repo);
    QTest::newRow("dot-segments climbing out of the repository")
        << base + QStringLiteral("/../../../x/y/releases/download/v2.0.0/a.bin") << false;
    QTest::newRow("encoded dot-segments lower case")
        << base + QStringLiteral("/%2e%2e/%2e%2e/%2e%2e/x/y/releases/download/v2.0.0/a.bin") << false;
    QTest::newRow("encoded dot-segments upper case")
        << base + QStringLiteral("/%2E%2E/%2E%2E/%2E%2E/x/y/releases/download/v2.0.0/a.bin") << false;
    QTest::newRow("encoded slash in the path") << base + QStringLiteral("/v2.0.0%2Fa.bin") << false;
    QTest::newRow("repository in other letter case")
        << QStringLiteral("https://github.com/%1/releases/download/v2.0.0/a.bin").arg(repo.toUpper()) << false;
    QTest::newRow("query string") << good + QStringLiteral("?x=1") << false;
    QTest::newRow("fragment") << good + QStringLiteral("#x") << false;
    QTest::newRow("another tag than the release's") << base + QStringLiteral("/v1.0.0/a.bin") << false;
    QTest::newRow("another asset than the platform's") << base + QStringLiteral("/v2.0.0/b.bin") << false;
    QTest::newRow("extra path segment") << base + QStringLiteral("/v2.0.0/x/a.bin") << false;
}

void TitanUpdaterTest::_downloadUrlAllowlist()
{
    QFETCH(QString, url);
    QFETCH(bool, accepted);

    const QString asset = QStringLiteral("a.bin");
    const TitanUpdater::Release release = TitanUpdater::parseRelease(
        releaseWithAsset(asset, url, kDigest), TitanUpdater::Stable, QStringLiteral("v1.0.0"), asset);
    if (accepted) {
        QCOMPARE(release.assetUrl, url);
    } else {
        QVERIFY2(release.assetUrl.isEmpty(), qPrintable(QStringLiteral("accepted %1").arg(release.assetUrl)));
    }
}

void TitanUpdaterTest::_windowsAssetWithoutDigestIsNotInstallable()
{
#if defined(Q_OS_WIN)
    const QString asset = QStringLiteral("a.exe");
    const QString url = QStringLiteral("https://github.com/%1/releases/download/v2.0.0/a.exe")
                            .arg(QLatin1String(TITAN_TEST_REPOSITORY));

    // The checksum is the only integrity check on the installer, so an asset without one must not be offered
    const TitanUpdater::Release noDigest = TitanUpdater::parseRelease(
        releaseWithAsset(asset, url, QString()), TitanUpdater::Stable, QStringLiteral("v1.0.0"), asset);
    QCOMPARE(int(noDigest.assetProblem), int(TitanUpdater::Release::AssetNoDigest));
    QVERIFY(noDigest.assetUrl.isEmpty());

    // Keeps today's behavior: with a digest the asset is offered
    const TitanUpdater::Release withDigest = TitanUpdater::parseRelease(
        releaseWithAsset(asset, url, kDigest), TitanUpdater::Stable, QStringLiteral("v1.0.0"), asset);
    QCOMPARE(withDigest.assetUrl, url);
    QCOMPARE(withDigest.sha256.size(), qsizetype(32));
#else
    QSKIP("The digest is mandatory on Windows only");
#endif
}

void TitanUpdaterTest::_windowsMalformedDigestIsNotInstallable_data()
{
    QTest::addColumn<QString>("digest");

    const QString hex32 = QStringLiteral("00ff00ff00ff00ff00ff00ff00ff00ff00ff00ff00ff00ff00ff00ff00ff00ff");
    QTest::newRow("not hex") << QStringLiteral("sha256:zz");
    QTest::newRow("empty hash") << QStringLiteral("sha256:");
    QTest::newRow("31 bytes") << QStringLiteral("sha256:") + hex32.left(62);
    QTest::newRow("33 bytes") << QStringLiteral("sha256:") + hex32 + QStringLiteral("00");
    QTest::newRow("odd number of digits") << QStringLiteral("sha256:") + hex32.left(63);
    QTest::newRow("other algorithm") << QStringLiteral("md5:") + hex32;
    QTest::newRow("no prefix") << hex32;
}

void TitanUpdaterTest::_windowsMalformedDigestIsNotInstallable()
{
#if defined(Q_OS_WIN)
    QFETCH(QString, digest);

    const QString asset = QStringLiteral("a.exe");
    const QString url = QStringLiteral("https://github.com/%1/releases/download/v2.0.0/a.exe")
                            .arg(QLatin1String(TITAN_TEST_REPOSITORY));
    const TitanUpdater::Release release = TitanUpdater::parseRelease(
        releaseWithAsset(asset, url, digest), TitanUpdater::Stable, QStringLiteral("v1.0.0"), asset);
    // A digest that is not a SHA-256 is no digest: no download is offered
    QVERIFY2(release.assetUrl.isEmpty(), qPrintable(QStringLiteral("offered %1 with digest '%2'")
                                                         .arg(release.assetUrl, digest)));
#else
    QSKIP("The digest is mandatory on Windows only");
#endif
}

void TitanUpdaterTest::_droppedAssetReportsItsReason_data()
{
    QTest::addColumn<QString>("url");
    QTest::addColumn<QString>("digest");
    QTest::addColumn<QString>("assetName");
    QTest::addColumn<int>("problem");

    const QString good = QStringLiteral("https://github.com/%1/releases/download/v2.0.0/a.bin")
                             .arg(QLatin1String(TITAN_TEST_REPOSITORY));
    const QString a = QStringLiteral("a.bin");

    // Keeps today's behavior: a usable asset reports no problem
    QTest::newRow("usable") << good << kDigest << a << int(TitanUpdater::Release::AssetUsable);
    QTest::newRow("release has no asset for this platform")
        << good << kDigest << QStringLiteral("other.bin") << int(TitanUpdater::Release::AssetMissing);
    QTest::newRow("download link outside the repository")
        << QStringLiteral("https://evil.example/x/releases/download/v2.0.0/a.bin") << kDigest << a
        << int(TitanUpdater::Release::AssetBadUrl);
#if defined(Q_OS_WIN)
    QTest::newRow("no digest") << good << QString() << a << int(TitanUpdater::Release::AssetNoDigest);
    QTest::newRow("malformed digest") << good << QStringLiteral("sha256:zz") << a << int(TitanUpdater::Release::AssetNoDigest);
#endif
}

void TitanUpdaterTest::_droppedAssetReportsItsReason()
{
    QFETCH(QString, url);
    QFETCH(QString, digest);
    QFETCH(QString, assetName);
    QFETCH(int, problem);

    // The release holds an asset named a.bin; assetName is the name this platform asks for
    const TitanUpdater::Release release = TitanUpdater::parseRelease(
        releaseWithAsset(QStringLiteral("a.bin"), url, digest), TitanUpdater::Stable, QStringLiteral("v1.0.0"), assetName);
    QCOMPARE(int(release.assetProblem), problem);
}

void TitanUpdaterTest::_describeVersionIsOlderThanLaterTag()
{
    // Behavior-keeping test: expected to pass already
    QVERIFY(QGCVersionCheck::isNewerVersion(QStringLiteral("v1.1.0-12-g3d9d34cea"), QStringLiteral("v2.0.0")));
}

void TitanUpdaterTest::_developmentChannelAvailableFollowsRepository()
{
    TitanUpdater updater;
    const QVariant available = updater.property("developmentChannelAvailable");
    QVERIFY2(available.isValid(), "TitanUpdater has no developmentChannelAvailable property");
    QCOMPARE(available.toBool(), publishesDevRelease(kRepo));
}

void TitanUpdaterTest::_storedDevelopmentChannelIsIgnoredWithoutDevelopmentChannel()
{
    const ChannelSettingGuard guard;
    ChannelSettingGuard::store(static_cast<int>(TitanUpdater::Development));

    TitanUpdater updater;
    const TitanUpdater::Channel expected =
        publishesDevRelease(kRepo) ? TitanUpdater::Development : TitanUpdater::Stable;
    QCOMPARE(updater.channel(), expected);
}

void TitanUpdaterTest::_setDevelopmentChannelIsRefusedWithoutDevelopmentChannel()
{
    const ChannelSettingGuard guard;
    ChannelSettingGuard::store(static_cast<int>(TitanUpdater::Stable));

    TitanUpdater updater;
    QSignalSpy spy(&updater, &TitanUpdater::channelChanged);
    QVERIFY(spy.isValid());
    updater.setChannel(TitanUpdater::Development);

    const bool devRepo = publishesDevRelease(kRepo);
    QCOMPARE(updater.channel(), devRepo ? TitanUpdater::Development : TitanUpdater::Stable);
    QCOMPARE(spy.count(), devRepo ? 1 : 0);
}

void TitanUpdaterTest::_developmentChannelIsOfferedOnlyForTitanAndDhhRepositories_data()
{
    QTest::addColumn<QString>("repository");
    QTest::addColumn<bool>("expected");

    QTest::newRow("Titan repository") << kTitanRepo << true;
    QTest::newRow("DHH repository") << kDhhRepo << true;
    QTest::newRow("another fork") << QStringLiteral("someone/TitanGroundControl") << false;
    QTest::newRow("DHH name under another owner") << QStringLiteral("someone/DHHGroundControl") << false;
    QTest::newRow("DHH repository with a suffix") << QStringLiteral("mrhim08/DHHGroundControl-fork") << false;
    QTest::newRow("DHH repository with a prefix") << QStringLiteral("xmrhim08/DHHGroundControl") << false;
    QTest::newRow("empty") << QString() << false;
}

void TitanUpdaterTest::_developmentChannelIsOfferedOnlyForTitanAndDhhRepositories()
{
    QFETCH(QString, repository);
    QFETCH(bool, expected);

    QCOMPARE(UpdateRepository::hasDevelopmentChannel(repository), expected);
}

void TitanUpdaterTest::_versionCheckIsSuppressedForAnyUpdateRepository_data()
{
    QTest::addColumn<QString>("repository");
    QTest::addColumn<bool>("expected");

    QTest::newRow("DHH repository") << kDhhRepo << true;
    QTest::newRow("Titan repository") << kTitanRepo << true;
    QTest::newRow("another fork") << QStringLiteral("someone/OtherGroundControl") << true;
    QTest::newRow("no repository") << QString() << false;
}

void TitanUpdaterTest::_versionCheckIsSuppressedForAnyUpdateRepository()
{
    QFETCH(QString, repository);
    QFETCH(bool, expected);

    QCOMPARE(UpdateRepository::suppressesVersionCheck(repository), expected);
}

void TitanUpdaterTest::_versionCheckIsSuppressedForThisBuild()
{
    // This build has an update repository, so the version check must not run in it
    QVERIFY(UpdateRepository::suppressesVersionCheck(kRepo));
}

UT_REGISTER_TEST(TitanUpdaterTest, TestLabel::Unit)
