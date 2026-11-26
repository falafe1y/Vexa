#pragma once

#include "LedgerService.h"
#include <QTimer>

namespace services {
class SavingsClock final : public QObject
{
    Q_OBJECT
public:
    explicit SavingsClock(LedgerService& ledger, QObject* parent = nullptr);
private:
    void check();
    void schedule();
    LedgerService& ledger_;
    QTimer timer_;
    QDate lastDate_;
    bool started_ = false;
    bool pending_ = false;
};
}
