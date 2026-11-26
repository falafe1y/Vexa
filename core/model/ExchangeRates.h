#pragma once

#include "ExchangeRate.h"

#include <QDate>
#include <QMetaType>

#include <map>
#include <string>

namespace core::model {

// Неизменяемый набор котировок на дату действия. Цены хранятся без double.
class ExchangeRates final
{
public:
    struct Quote {
        qint64 rubTenThousandths = 0;
        qint64 nominal = 1;
        bool operator==(const Quote&) const = default;
    };
    using Quotes = std::map<std::string, Quote>;

    ExchangeRates() = default;
    ExchangeRates(QDate date, Quotes quotes);

    [[nodiscard]] QDate date() const noexcept { return date_; }
    [[nodiscard]] bool available() const noexcept { return date_.isValid(); }
    [[nodiscard]] const Quotes& quotes() const noexcept { return quotes_; }
    [[nodiscard]] bool canConvert(Currency from, Currency to) const noexcept;
    [[nodiscard]] ExchangeRate rate(Currency from, Currency to) const;
    bool operator==(const ExchangeRates&) const = default;

private:
    QDate date_;
    Quotes quotes_;
};

} // namespace core::model

Q_DECLARE_METATYPE(core::model::ExchangeRates)
