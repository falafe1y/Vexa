#pragma once

#include <QDate>
#include <QString>
#include <QUuid>

namespace core::db { class Database; }
namespace core::model { class Ledger; class SavingsTerms; }

namespace services {

class SavingsService final
{
public:
    SavingsService(core::db::Database& database, core::model::Ledger& ledger)
        : database_(database), ledger_(ledger) {}

    QUuid create(const QString& name, const QString& currencyCode, qint64 amountMinor,
                 const core::model::SavingsTerms& terms);
    QUuid update(const QUuid& id, const QString& name, const QString& currencyCode,
                 qint64 amountMinor, const core::model::SavingsTerms& terms);
    // Вызывается внутри транзакции владельца соединения, возвращает признак изменения.
    bool synchronize(QDate today);
    static QDate today();

private:
    core::db::Database& database_;
    core::model::Ledger& ledger_;
};

} // namespace services
