#include "Database.h"

#include <QRegularExpression>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>
#include <stdexcept>

namespace core::db {
namespace {
void execute(const QString& sql) {
    QSqlQuery query(QSqlDatabase::database());
    if (!query.exec(sql)) throw std::runtime_error(query.lastError().text().toStdString());
}
void prepared(QSqlQuery& query, const QString& sql) {
    if (!query.prepare(sql)) throw std::runtime_error(query.lastError().text().toStdString());
}
void run(QSqlQuery& query) {
    if (!query.exec()) throw std::runtime_error(query.lastError().text().toStdString());
}
}

void Database::beginTransaction() { execute(QStringLiteral("BEGIN IMMEDIATE")); }
void Database::commitTransaction() { execute(QStringLiteral("COMMIT")); }
void Database::rollbackTransaction() noexcept { QSqlDatabase::database().rollback(); }

void Database::migrateSavings()
{
    QString schema;
    {
        QSqlQuery query(QSqlDatabase::database());
        if (!query.exec(QStringLiteral("SELECT sql FROM sqlite_master WHERE type='table' AND name='accounts'"))
            || !query.next()) throw std::runtime_error("Cannot read account schema");
        schema = query.value(0).toString();
    }
    const QRegularExpression oldCheck(QStringLiteral(R"(type\s+IN\s*\(\s*0\s*,\s*1\s*,\s*2\s*(?:,\s*3\s*(?:,\s*4\s*)?)?\))"),
                                       QRegularExpression::CaseInsensitiveOption);
    const bool rebuild = oldCheck.match(schema).hasMatch();
    // SQLite не меняет CHECK через ALTER. Пересоздаём только таблицу счетов,
    // сохраняя все ID и внешние ссылки, под единой транзакцией.
    if (rebuild) execute(QStringLiteral("PRAGMA foreign_keys=OFF"));
    beginTransaction();
    try {
        if (rebuild) {
            schema.replace(oldCheck, QStringLiteral("type IN (0,1,2,3,4,5)"));
            // После ALTER TABLE SQLite сохраняет имя таблицы в кавычках.
            const QRegularExpression tableName(QStringLiteral(
                R"sql(^CREATE\s+TABLE\s+(?:IF\s+NOT\s+EXISTS\s+)?(?:"accounts"|`accounts`|\[accounts\]|accounts)(?=\s|\())sql"),
                QRegularExpression::CaseInsensitiveOption);
            if (!tableName.match(schema).hasMatch())
                throw std::runtime_error("Не удалось определить таблицу счетов для обновления");
            schema.replace(tableName, QStringLiteral("CREATE TABLE accounts_savings_upgrade"));
            execute(schema);
            execute(QStringLiteral("INSERT INTO accounts_savings_upgrade SELECT * FROM accounts"));
            execute(QStringLiteral("DROP TABLE accounts"));
            execute(QStringLiteral("ALTER TABLE accounts_savings_upgrade RENAME TO accounts"));
        }
        {
            QSqlQuery info(QSqlDatabase::database());
            if (!info.exec(QStringLiteral("PRAGMA table_info(operations)")))
                throw std::runtime_error(info.lastError().text().toStdString());
            bool found = false;
            while (info.next()) if (info.value(1).toString() == QStringLiteral("savings_interest")) found = true;
            info.finish();
            if (!found) execute(QStringLiteral("ALTER TABLE operations ADD COLUMN savings_interest INTEGER NOT NULL DEFAULT 0 CHECK(savings_interest IN(0,1))"));
        }
        execute(QStringLiteral(R"(
            CREATE TABLE IF NOT EXISTS savings_terms (
                account_id TEXT PRIMARY KEY REFERENCES accounts(id) ON DELETE CASCADE,
                start_date TEXT NOT NULL, payout INTEGER NOT NULL CHECK(payout IN(0,1)),
                basis INTEGER NOT NULL CHECK(basis IN(0,1)),
                payment_day INTEGER NOT NULL CHECK(payment_day BETWEEN 1 AND 31),
                closed_date TEXT NOT NULL DEFAULT '', CHECK(payout=1 OR basis=0)
            )
        )"));
        execute(QStringLiteral(R"(
            CREATE TABLE IF NOT EXISTS savings_rates (
                account_id TEXT NOT NULL REFERENCES savings_terms(account_id) ON DELETE CASCADE,
                from_date TEXT NOT NULL, annual_units INTEGER NOT NULL
                    CHECK(typeof(annual_units)='integer' AND annual_units>=0),
                PRIMARY KEY(account_id, from_date)
            )
        )"));
        execute(QStringLiteral("CREATE UNIQUE INDEX IF NOT EXISTS savings_payment_once ON operations(account_id,date) WHERE savings_interest=1"));
        QSqlQuery check(QSqlDatabase::database());
        if (!check.exec(QStringLiteral("PRAGMA foreign_key_check")) || check.next())
            throw std::runtime_error("Нарушены связи базы данных при обновлении");
        check.finish();
        commitTransaction();
    } catch (...) {
        rollbackTransaction();
        if (rebuild) execute(QStringLiteral("PRAGMA foreign_keys=ON"));
        throw;
    }
    if (rebuild) execute(QStringLiteral("PRAGMA foreign_keys=ON"));
}

void Database::saveSavingsTerms(const QUuid& id, const core::model::SavingsTerms& terms)
{
    QSqlQuery query(QSqlDatabase::database());
    prepared(query, QStringLiteral("INSERT INTO savings_terms VALUES(:id,:start,:payout,:basis,:day,:closed) "
        "ON CONFLICT(account_id) DO UPDATE SET start_date=excluded.start_date,payout=excluded.payout,"
        "basis=excluded.basis,payment_day=excluded.payment_day,closed_date=excluded.closed_date"));
    query.bindValue(QStringLiteral(":id"), id.toString(QUuid::WithoutBraces));
    query.bindValue(QStringLiteral(":start"), terms.start().toString(Qt::ISODate));
    query.bindValue(QStringLiteral(":payout"), static_cast<int>(terms.payout()));
    query.bindValue(QStringLiteral(":basis"), static_cast<int>(terms.basis()));
    query.bindValue(QStringLiteral(":day"), terms.paymentDay());
    query.bindValue(QStringLiteral(":closed"), terms.closed().isValid() ? terms.closed().toString(Qt::ISODate) : QStringLiteral(""));
    run(query);
    prepared(query, QStringLiteral("DELETE FROM savings_rates WHERE account_id=:id"));
    query.bindValue(QStringLiteral(":id"), id.toString(QUuid::WithoutBraces));
    run(query);
    prepared(query, QStringLiteral("INSERT INTO savings_rates VALUES(:id,:from,:rate)"));
    for (const auto& rate : terms.rates()) {
        query.bindValue(QStringLiteral(":id"), id.toString(QUuid::WithoutBraces));
        query.bindValue(QStringLiteral(":from"), rate.from.toString(Qt::ISODate));
        query.bindValue(QStringLiteral(":rate"), rate.annualUnits);
        run(query);
    }
}

QHash<QUuid, core::model::SavingsTerms> Database::loadSavingsTerms() const
{
    using namespace core::model;
    QHash<QUuid, SavingsTerms> result;
    QSqlQuery query(QSqlDatabase::database());
    if (!query.exec(QStringLiteral("SELECT * FROM savings_terms")))
        throw std::runtime_error(query.lastError().text().toStdString());
    while (query.next()) {
        const QUuid id(query.value(0).toString());
        QSqlQuery rateQuery(QSqlDatabase::database());
        prepared(rateQuery, QStringLiteral("SELECT from_date,annual_units FROM savings_rates WHERE account_id=:id ORDER BY from_date"));
        rateQuery.bindValue(QStringLiteral(":id"), id.toString(QUuid::WithoutBraces));
        run(rateQuery);
        std::vector<SavingsRate> rates;
        while (rateQuery.next()) {
            bool valid = false;
            const auto annual = rateQuery.value(1).toLongLong(&valid);
            if (!valid) throw std::runtime_error("Invalid savings rate");
            rates.push_back({QDate::fromString(rateQuery.value(0).toString(), Qt::ISODate), annual});
        }
        if (rateQuery.lastError().isValid()) throw std::runtime_error(rateQuery.lastError().text().toStdString());
        result.insert(id, SavingsTerms(QDate::fromString(query.value(1).toString(), Qt::ISODate),
            static_cast<SavingsPayout>(query.value(2).toInt()), static_cast<SavingsBasis>(query.value(3).toInt()),
            query.value(4).toInt(), std::move(rates), QDate::fromString(query.value(5).toString(), Qt::ISODate)));
    }
    if (query.lastError().isValid()) throw std::runtime_error(query.lastError().text().toStdString());
    return result;
}

} // namespace core::db
