// Built in place of TitanAnalytics.cc: the DHH build sends no usage data anywhere. What is left is what the rest of
// the app uses: the instance, the flight tracker and its summary shown on disarm.

#include <QtCore/QCoreApplication>
#include <QtQml/QJSEngine>

#include "FlightTracker.h"
#include "TitanAnalytics.h"

TitanAnalytics::TitanAnalytics(QObject* parent)
    : QObject(parent)
{
}

TitanAnalytics::~TitanAnalytics() = default;

TitanAnalytics* TitanAnalytics::instance()
{
    static QPointer<TitanAnalytics> analytics;
    if (!analytics) {
        analytics = new TitanAnalytics(QCoreApplication::instance());
    }
    return analytics;
}

TitanAnalytics* TitanAnalytics::create(QQmlEngine*, QJSEngine*)
{
    TitanAnalytics* const analytics = instance();
    QJSEngine::setObjectOwnership(analytics, QJSEngine::CppOwnership);
    return analytics;
}

void TitanAnalytics::start()
{
    if (_started) {
        return;
    }
    _started = true;

    _flights = new FlightTracker(this);
    (void) connect(_flights, &FlightTracker::summaryReady, this, &TitanAnalytics::flightSummary);
}

void TitanAnalytics::appClosing()
{
    if (_flights) {
        _flights->endAll(QStringLiteral("app_closed"));
    }
}

void TitanAnalytics::screen(const QString&, const QString&)
{
}

void TitanAnalytics::capture(const QString&, const QJsonObject&)
{
}

void TitanAnalytics::timing(const QString&, const QString&, qint64, const QString&)
{
}

void TitanAnalytics::firmwareUpload(const QString&, const QString&)
{
}

void TitanAnalytics::flush(int)
{
}
