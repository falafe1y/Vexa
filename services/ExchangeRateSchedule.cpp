#include "ExchangeRateSchedule.h"

#include <QSettings>
#include <QTimeZone>

#include <algorithm>

namespace services {

QDateTime ExchangeRateSchedule::moscowTime(const QDateTime& now)
{
    return now.toTimeZone(QTimeZone("Europe/Moscow"));
}

QDateTime ExchangeRateSchedule::latestSlot(const QDateTime& now)
{
    const auto local = moscowTime(now);
    const QTimeZone zone("Europe/Moscow");
    if (local.time() >= QTime(18, 0)) return QDateTime(local.date(), QTime(18, 0), zone);
    if (local.time() >= QTime(8, 0)) return QDateTime(local.date(), QTime(8, 0), zone);
    return QDateTime(local.date().addDays(-1), QTime(18, 0), zone);
}

QDateTime ExchangeRateSchedule::nextEvent(const QDateTime& now)
{
    const auto local = moscowTime(now);
    const QTimeZone zone("Europe/Moscow");
    auto next = QDateTime(local.date().addDays(1), QTime(0, 0), zone);
    for (const auto hour : {8, 18}) {
        const auto candidate = QDateTime(local.date(), QTime(hour, 0), zone);
        if (candidate > local) next = std::min(next, candidate);
    }
    return next;
}

bool ExchangeRateSchedule::claim(QSettings& settings, const QDateTime& now, bool initialCurrentDate)
{
    const auto local = moscowTime(now);
    const auto slot = latestSlot(now);
    const auto previous = settings.value(QStringLiteral("lastSlot")).toDateTime();
    if (!initialCurrentDate && previous.isValid() && previous >= slot) return false;
    const auto storedDate = settings.value(QStringLiteral("attemptDate")).toDate();
    const int attempts = storedDate == local.date()
        ? settings.value(QStringLiteral("attempts"), 0).toInt() : 0;
    if (attempts >= 2) return false;
    settings.setValue(QStringLiteral("attemptDate"), local.date());
    settings.setValue(QStringLiteral("attempts"), attempts + 1);
    settings.setValue(QStringLiteral("lastSlot"), slot);
    settings.sync();
    return settings.status() == QSettings::NoError;
}

} // namespace services
