#include "ExchangeRateService.h"
#include "ExchangeRateSchedule.h"

#include <QDebug>
#include <QDir>
#include <QGuiApplication>
#include <QStandardPaths>

namespace services {

ExchangeRateService::ExchangeRateService(LedgerService& ledger, QObject* parent)
    : QObject(parent), ledger_(ledger), schedule_(QDir(QStandardPaths::writableLocation(
          QStandardPaths::AppDataLocation)).filePath(QStringLiteral("currency-updates.ini")),
          QSettings::IniFormat)
{
    timer_.setSingleShot(true);
    timer_.setTimerType(Qt::PreciseTimer);
    connect(&timer_, &QTimer::timeout, this, &ExchangeRateService::check);
    connect(&ledger_, &LedgerService::loaded, this, [this](qint64, qint64, qint64) {
        started_ = true;
        check();
    }, Qt::QueuedConnection);
    connect(qGuiApp, &QGuiApplication::applicationStateChanged, this, [this](Qt::ApplicationState state) {
        if (state == Qt::ApplicationActive) check();
    });
    connect(&client_, &api::CbrCurrencyClient::received, this,
        [this](const core::model::ExchangeRates& rates) {
            downloadedDate_ = rates.date();
            pending_ = false;
            cachePending_ = true;
            ledger_.storeExchangeRates(rates,
                ExchangeRateSchedule::moscowTime(QDateTime::currentDateTimeUtc()).date());
        });
    connect(&client_, &api::CbrCurrencyClient::failed, this, [this](const QString& message) {
        pending_ = false;
        qWarning() << "Курсы ЦБ:" << message;
        scheduleNext();
    });
    connect(&ledger_, &LedgerService::exchangeRateCacheReady, this, [this](QDate effectiveDate) {
        cachePending_ = false;
        available_ = effectiveDate.isValid();
        const auto today = ExchangeRateSchedule::moscowTime(QDateTime::currentDateTimeUtc()).date();
        // При первом запуске или после перерыва завтрашний набор не заменяет
        // недостающие сегодняшние курсы. Дополнительный запрос входит в предел.
        if (downloadedDate_ > today && (!available_ || effectiveDate < today)) fetch(true);
        else fetch();
        scheduleNext();
    }, Qt::QueuedConnection);
    connect(&ledger_, &LedgerService::requestFailed, this,
        [this](const QString& request, const QString& message) {
            if (request != QStringLiteral("exchangeRates")) return;
            cachePending_ = false;
            qWarning() << "Сохранение курсов ЦБ:" << message;
            scheduleNext();
        }, Qt::QueuedConnection);
}

void ExchangeRateService::check()
{
    if (!started_) return;
    const auto today = ExchangeRateSchedule::moscowTime(QDateTime::currentDateTimeUtc()).date();
    if (activeDate_ != today) {
        activeDate_ = today;
        cachePending_ = true;
        // Активация заранее сохранённого курса в полночь не требует сети.
        ledger_.activateExchangeRates(today);
    } else {
        fetch();
    }
    scheduleNext();
}

void ExchangeRateService::fetch(bool initialCurrentDate)
{
    if (!started_ || pending_ || cachePending_) return;
    const auto now = QDateTime::currentDateTimeUtc();
    if (!initialCurrentDate && available_
        && ExchangeRateSchedule::moscowTime(now).time() < QTime(8, 0)) return;
    if (!ExchangeRateSchedule::claim(schedule_, now, initialCurrentDate)) return;
    pending_ = true;
    client_.request(initialCurrentDate ? ExchangeRateSchedule::moscowTime(now).date() : QDate{});
}

void ExchangeRateService::scheduleNext()
{
    if (!started_) return;
    const auto now = QDateTime::currentDateTimeUtc();
    timer_.start(static_cast<int>(qMax<qint64>(1, now.msecsTo(ExchangeRateSchedule::nextEvent(now)))));
}

} // namespace services
