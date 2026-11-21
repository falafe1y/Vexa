#pragma once

#include <QDateTime>

class QSettings;

namespace services {

class ExchangeRateSchedule final
{
public:
    [[nodiscard]] static QDateTime moscowTime(const QDateTime& now);
    [[nodiscard]] static QDateTime latestSlot(const QDateTime& now);
    [[nodiscard]] static QDateTime nextEvent(const QDateTime& now);
    // Метка записывается до обращения к сети. Перезапуск не сбрасывает предел.
    [[nodiscard]] static bool claim(QSettings& settings, const QDateTime& now,
                                    bool initialCurrentDate = false);
};

} // namespace services
