#pragma once

#include "CbrCurrencyClient.h"
#include "LedgerService.h"

#include <QSettings>
#include <QTimer>

namespace services {

class ExchangeRateService final : public QObject
{
    Q_OBJECT
public:
    explicit ExchangeRateService(LedgerService& ledger, QObject* parent = nullptr);

private:
    void check();
    void fetch(bool initialCurrentDate = false);
    void scheduleNext();

    LedgerService& ledger_;
    api::CbrCurrencyClient client_;
    QSettings schedule_;
    QTimer timer_;
    QDate activeDate_;
    QDate downloadedDate_;
    bool started_ = false;
    bool pending_ = false;
    bool cachePending_ = false;
    bool available_ = false;
};

} // namespace services
