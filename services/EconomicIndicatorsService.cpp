#include "EconomicIndicatorsService.h"

#include <QDebug>
#include <QDir>
#include <QGuiApplication>
#include <QLockFile>
#include <QStandardPaths>
#include <QTimeZone>

namespace services {
namespace {
QTimeZone moscowZone() { return QTimeZone::fromSecondsAheadOfUtc(3 * 60 * 60); }
}

EconomicIndicatorsService::EconomicIndicatorsService(const QString& cachePath, QObject* parent)
    : QObject(parent), client_(this), cache_(cachePath.isEmpty()
          ? QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation))
                .filePath(QStringLiteral("economic-indicators.ini"))
          : cachePath, QSettings::IniFormat)
{
    load();
    timer_.setSingleShot(true);
    connect(&timer_, &QTimer::timeout, this, [this] { check(); });
    if (qGuiApp) {
        connect(qGuiApp, &QGuiApplication::applicationStateChanged, this,
            [this](Qt::ApplicationState state) {
                if (state == Qt::ApplicationActive) check();
            });
    }
    connect(&client_, &api::CbrIndicatorsClient::keyRateReceived, this,
        [this](QDate date, int value) { store(QStringLiteral("keyRate"), date, value); });
    connect(&client_, &api::CbrIndicatorsClient::inflationReceived, this,
        [this](QDate date, int value) { store(QStringLiteral("inflation"), date, value); });
    connect(&client_, &api::CbrIndicatorsClient::failed, this,
        [](const QString& message) { qWarning() << "Показатели ЦБ:" << message; });
}

void EconomicIndicatorsService::load()
{
    const auto read = [this](const QString& group) {
        const auto date = QDate::fromString(cache_.value(group + QStringLiteral("/date")).toString(), Qt::ISODate);
        bool valid = false;
        const auto value = cache_.value(group + QStringLiteral("/hundredths")).toInt(&valid);
        if (!date.isValid() || !valid || value < (group == QLatin1String("keyRate") ? 0 : -10000)
            || value > 99999) return core::model::EconomicIndicator{};
        return core::model::EconomicIndicator{date, value};
    };
    const auto rate = read(QStringLiteral("keyRate"));
    const auto inflation = read(QStringLiteral("inflation"));
    if (rate.date == keyRate_.date && rate.hundredths == keyRate_.hundredths
        && inflation.date == inflation_.date && inflation.hundredths == inflation_.hundredths) return;
    keyRate_ = rate;
    inflation_ = inflation;
    emit changed();
}

void EconomicIndicatorsService::store(const QString& group, QDate date, int hundredths)
{
    cache_.setValue(group + QStringLiteral("/date"), date.toString(Qt::ISODate));
    cache_.setValue(group + QStringLiteral("/hundredths"), hundredths);
    cache_.sync();
    if (cache_.status() != QSettings::NoError)
        qWarning() << "Не удалось сохранить показатели ЦБ";
    auto& value = group == QLatin1String("keyRate") ? keyRate_ : inflation_;
    value = {date, hundredths};
    emit changed();
}

void EconomicIndicatorsService::check(QDateTime now)
{
    if (!now.isValid()) return;
    scheduleNext(now);
    const auto today = now.toTimeZone(moscowZone()).date();
    // Отметка попытки сохраняется до сети: перезапуск и возврат в приложение
    // не приводят к повторным запросам в тот же календарный день Москвы.
    QLockFile lock(cache_.fileName() + QStringLiteral(".daily-lock"));
    if (!lock.tryLock(0)) return;
    cache_.sync();
    load();
    const auto attempted = QDate::fromString(
        cache_.value(QStringLiteral("schedule/lastAttemptDate")).toString(), Qt::ISODate);
    if (attempted >= today) return;
    cache_.setValue(QStringLiteral("schedule/lastAttemptDate"), today.toString(Qt::ISODate));
    cache_.sync();
    if (cache_.status() != QSettings::NoError) {
        qWarning() << "Не удалось сохранить расписание показателей ЦБ";
        return;
    }
    client_.request(today);
}

void EconomicIndicatorsService::scheduleNext(QDateTime now)
{
    const auto tomorrow = now.toTimeZone(moscowZone()).date().addDays(1);
    const QDateTime midnight(tomorrow, QTime(0, 0), moscowZone());
    timer_.start(static_cast<int>(qMax<qint64>(1, now.msecsTo(midnight))));
}

} // namespace services
