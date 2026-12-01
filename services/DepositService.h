#pragma once
#include "DepositTerms.h"

namespace core::db { class Database; }
namespace core::model { class Ledger; }
namespace services {
class DepositService final
{
public:
    DepositService(core::db::Database& db, core::model::Ledger& ledger) : database_(db), ledger_(ledger) {}
    QUuid create(const QString& name, const QString& currency, qint64 amount, const core::model::DepositTerms& terms);
    QUuid update(const QUuid& id, const QString& name, qint64 annualUnits, QDate today);
    bool synchronize(QDate today);
private:
    core::db::Database& database_;
    core::model::Ledger& ledger_;
};
}
