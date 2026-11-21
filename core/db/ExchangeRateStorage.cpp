#include "Database.h"

#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

#include <stdexcept>
#include <utility>

namespace core::db {

core::model::ExchangeRates Database::loadExchangeRates(QDate notAfter) const
{
    QSqlQuery query{QSqlDatabase::database()};
    if (!query.prepare(QStringLiteral(
            "SELECT currency_code, value, nominal, date FROM exchange_rates "
            "WHERE date = (SELECT MAX(date) FROM exchange_rates WHERE date <= :date)"))) {
        throw std::runtime_error(query.lastError().text().toStdString());
    }
    query.bindValue(QStringLiteral(":date"), notAfter.toString(Qt::ISODate));
    if (!query.exec()) throw std::runtime_error(query.lastError().text().toStdString());
    core::model::ExchangeRates::Quotes quotes;
    QDate date;
    while (query.next()) {
        bool priceValid = false, nominalValid = false;
        const auto value = query.value(1).toLongLong(&priceValid);
        const auto nominal = query.value(2).toLongLong(&nominalValid);
        if (!priceValid || !nominalValid) throw std::runtime_error("Invalid cached exchange rate");
        quotes.emplace(query.value(0).toString().toStdString(),
                       core::model::ExchangeRates::Quote{value, nominal});
        date = QDate::fromString(query.value(3).toString(), Qt::ISODate);
    }
    if (query.lastError().isValid()) throw std::runtime_error(query.lastError().text().toStdString());
    return quotes.empty() ? core::model::ExchangeRates{} : core::model::ExchangeRates(date, std::move(quotes));
}

void Database::saveExchangeRates(const core::model::ExchangeRates& rates)
{
    if (!rates.available()) throw std::invalid_argument("Cannot save empty exchange rates");
    auto connection = QSqlDatabase::database();
    if (!connection.transaction()) throw std::runtime_error(connection.lastError().text().toStdString());
    try {
        QSqlQuery query{connection};
        if (!query.prepare(QStringLiteral(
                "INSERT INTO exchange_rates(date, currency_code, value, nominal) "
                "VALUES(:date, :code, :value, :nominal) "
                "ON CONFLICT(date, currency_code) DO UPDATE SET value=excluded.value, nominal=excluded.nominal"))) {
            throw std::runtime_error(query.lastError().text().toStdString());
        }
        for (const auto& [code, quote] : rates.quotes()) {
            query.bindValue(QStringLiteral(":date"), rates.date().toString(Qt::ISODate));
            query.bindValue(QStringLiteral(":code"), QString::fromStdString(code));
            query.bindValue(QStringLiteral(":value"), quote.rubTenThousandths);
            query.bindValue(QStringLiteral(":nominal"), quote.nominal);
            if (!query.exec()) throw std::runtime_error(query.lastError().text().toStdString());
        }
        if (!connection.commit()) throw std::runtime_error(connection.lastError().text().toStdString());
    } catch (...) {
        connection.rollback();
        throw;
    }
}

} // namespace core::db
