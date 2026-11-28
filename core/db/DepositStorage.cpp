#include "Database.h"
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <stdexcept>

namespace core::db {
namespace {
void run(QSqlQuery& q) { if (!q.exec()) throw std::runtime_error(q.lastError().text().toStdString()); }
void sql(const QString& s) {
    QSqlQuery q(QSqlDatabase::database());
    if (!q.exec(s)) throw std::runtime_error(q.lastError().text().toStdString());
}
void prepare(QSqlQuery& q, const QString& s) {
    if (!q.prepare(s)) throw std::runtime_error(q.lastError().text().toStdString());
}
}
void Database::migrateDeposits()
{
    beginTransaction();
    try {
        QSqlQuery info(QSqlDatabase::database());
        if (!info.exec(QStringLiteral("PRAGMA table_info(operations)")))
            throw std::runtime_error(info.lastError().text().toStdString());
        bool found = false;
        while (info.next()) if (info.value(1).toString() == QLatin1String("deposit_account_id")) found = true;
        info.finish();
        if (!found) sql(QStringLiteral("ALTER TABLE operations ADD COLUMN deposit_account_id TEXT REFERENCES accounts(id)"));
        sql(QStringLiteral(R"(
            CREATE TABLE IF NOT EXISTS deposit_terms (
                account_id TEXT PRIMARY KEY REFERENCES accounts(id) ON DELETE CASCADE,
                opened_date TEXT NOT NULL, first_payment TEXT NOT NULL, maturity_date TEXT NOT NULL,
                payout INTEGER NOT NULL CHECK(payout BETWEEN 0 AND 4),
                replenish INTEGER NOT NULL CHECK(replenish IN(0,1)),
                withdraw INTEGER NOT NULL CHECK(withdraw IN(0,1)),
                capitalize INTEGER NOT NULL CHECK(capitalize IN(0,1)),
                recipient_id TEXT REFERENCES accounts(id),
                CHECK((capitalize=1 AND recipient_id IS NULL) OR (capitalize=0 AND recipient_id IS NOT NULL))
            )
        )"));
        sql(QStringLiteral(R"(
            CREATE TABLE IF NOT EXISTS deposit_rates (
                account_id TEXT NOT NULL REFERENCES deposit_terms(account_id) ON DELETE CASCADE,
                from_date TEXT NOT NULL, annual_units INTEGER NOT NULL CHECK(typeof(annual_units)='integer' AND annual_units>=0),
                PRIMARY KEY(account_id,from_date)
            )
        )"));
        sql(QStringLiteral("CREATE UNIQUE INDEX IF NOT EXISTS deposit_payment_once ON operations(deposit_account_id,date) WHERE deposit_account_id IS NOT NULL"));
        commitTransaction();
    } catch (...) { rollbackTransaction(); throw; }
}
void Database::saveDepositTerms(const QUuid& id, const core::model::DepositTerms& t)
{
    QSqlQuery q(QSqlDatabase::database());
    prepare(q, QStringLiteral("INSERT INTO deposit_terms VALUES(:id,:opened,:first,:maturity,:payout,:replenish,:withdraw,:capitalize,:recipient) "
        "ON CONFLICT(account_id) DO UPDATE SET opened_date=excluded.opened_date,first_payment=excluded.first_payment,"
        "maturity_date=excluded.maturity_date,payout=excluded.payout,replenish=excluded.replenish,withdraw=excluded.withdraw,"
        "capitalize=excluded.capitalize,recipient_id=excluded.recipient_id"));
    q.bindValue(QStringLiteral(":id"), id.toString(QUuid::WithoutBraces));
    q.bindValue(QStringLiteral(":opened"), t.opened().toString(Qt::ISODate));
    q.bindValue(QStringLiteral(":first"), t.firstPayment().toString(Qt::ISODate));
    q.bindValue(QStringLiteral(":maturity"), t.maturity().isValid() ? t.maturity().toString(Qt::ISODate) : QStringLiteral(""));
    q.bindValue(QStringLiteral(":payout"), static_cast<int>(t.payout()));
    q.bindValue(QStringLiteral(":replenish"), t.replenishable());
    q.bindValue(QStringLiteral(":withdraw"), t.withdrawable());
    q.bindValue(QStringLiteral(":capitalize"), t.capitalized());
    q.bindValue(QStringLiteral(":recipient"), t.recipient().isNull() ? QVariant(QMetaType::fromType<QString>())
        : QVariant(t.recipient().toString(QUuid::WithoutBraces)));
    run(q);
    prepare(q, QStringLiteral("DELETE FROM deposit_rates WHERE account_id=:id"));
    q.bindValue(QStringLiteral(":id"), id.toString(QUuid::WithoutBraces)); run(q);
    prepare(q, QStringLiteral("INSERT INTO deposit_rates VALUES(:id,:from,:rate)"));
    for (const auto& rate : t.rates()) {
        q.bindValue(QStringLiteral(":id"), id.toString(QUuid::WithoutBraces));
        q.bindValue(QStringLiteral(":from"), rate.from.toString(Qt::ISODate));
        q.bindValue(QStringLiteral(":rate"), rate.annualUnits); run(q);
    }
}
QHash<QUuid, core::model::DepositTerms> Database::loadDepositTerms() const
{
    using namespace core::model;
    QHash<QUuid, DepositTerms> result;
    QSqlQuery q(QSqlDatabase::database());
    if (!q.exec(QStringLiteral("SELECT * FROM deposit_terms"))) throw std::runtime_error(q.lastError().text().toStdString());
    while (q.next()) {
        const QUuid id(q.value(0).toString());
        QSqlQuery r(QSqlDatabase::database());
        prepare(r, QStringLiteral("SELECT from_date,annual_units FROM deposit_rates WHERE account_id=:id ORDER BY from_date"));
        r.bindValue(QStringLiteral(":id"), id.toString(QUuid::WithoutBraces));run(r);
        std::vector<SavingsRate> rates;
        while (r.next()) rates.push_back({QDate::fromString(r.value(0).toString(), Qt::ISODate),r.value(1).toLongLong()});
        result.insert(id, DepositTerms(QDate::fromString(q.value(1).toString(), Qt::ISODate),
            QDate::fromString(q.value(2).toString(), Qt::ISODate), QDate::fromString(q.value(3).toString(), Qt::ISODate),
            static_cast<DepositPayout>(q.value(4).toInt()),q.value(5).toBool(),q.value(6).toBool(),q.value(7).toBool(),
            QUuid(q.value(8).toString()),std::move(rates)));
    }
    return result;
}
} // namespace core::db
