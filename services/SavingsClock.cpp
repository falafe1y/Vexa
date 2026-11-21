#include "SavingsClock.h"
#include "SavingsService.h"
#include <QDateTime>
#include <QGuiApplication>
#include <QTimeZone>

namespace services {
SavingsClock::SavingsClock(LedgerService& ledger, QObject* parent) : QObject(parent), ledger_(ledger)
{
    timer_.setSingleShot(true);
    timer_.setTimerType(Qt::PreciseTimer);
    connect(&timer_, &QTimer::timeout, this, &SavingsClock::check);
    connect(&ledger_, &LedgerService::loaded, this, [this](qint64, qint64, qint64) {
        started_ = true;
        check();
    }, Qt::QueuedConnection);
    connect(qGuiApp, &QGuiApplication::applicationStateChanged, this, [this](Qt::ApplicationState state) {
        if (state == Qt::ApplicationActive) check();
    });
    connect(&ledger_, &LedgerService::savingsSynchronized, this, [this](QDate date) {
        pending_ = false;
        lastDate_ = date;
        schedule();
    }, Qt::QueuedConnection);
    connect(&ledger_, &LedgerService::requestFailed, this, [this](const QString& request, const QString&) {
        if (request == QStringLiteral("savings")) { pending_ = false; timer_.start(60000); }
    }, Qt::QueuedConnection);
}
void SavingsClock::check()
{
    if (!started_) return;
    const auto today = SavingsService::today();
    if (!pending_ && lastDate_ != today) { pending_ = true; ledger_.synchronizeSavings(today); }
    else schedule();
}
void SavingsClock::schedule()
{
    const auto now = QDateTime::currentDateTimeUtc();
    const auto next = QDateTime(SavingsService::today().addDays(1), QTime(0, 0), QTimeZone("Europe/Moscow"));
    timer_.start(static_cast<int>(qMax<qint64>(1, now.msecsTo(next))));
}
}
