#pragma once

#include "CbrIndicatorsClient.h"

#include <QDateTime>
#include <QSettings>
#include <QTimer>

namespace services {

class EconomicIndicatorsService final : public QObject
{
    Q_OBJECT
public:
    explicit EconomicIndicatorsService(const QString& cachePath = {}, QObject* parent = nullptr);

    [[nodiscard]] core::model::EconomicIndicator keyRate() const { return keyRate_; }
    [[nodiscard]] core::model::EconomicIndicator inflation() const { return inflation_; }
    void check(QDateTime now = QDateTime::currentDateTimeUtc());

signals:
    void changed();

private:
    void load();
    void store(const QString& group, QDate date, int hundredths);
    void scheduleNext(QDateTime now);

    api::CbrIndicatorsClient client_;
    QSettings cache_;
    QTimer timer_;
    core::model::EconomicIndicator keyRate_;
    core::model::EconomicIndicator inflation_;
};

} // namespace services
