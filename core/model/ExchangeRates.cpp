#include "ExchangeRates.h"

#include <QtNumeric>

#include <array>
#include <numeric>
#include <stdexcept>
#include <utility>

namespace core::model {

ExchangeRates::ExchangeRates(QDate date, Quotes quotes)
    : date_(date), quotes_(std::move(quotes))
{
    if (!date_.isValid() || quotes_.size() != 3) {
        throw std::invalid_argument("Invalid exchange rate snapshot");
    }
    for (const auto* code : {"USD", "EUR", "CNY"}) {
        const auto quote = quotes_.find(code);
        if (quote == quotes_.end() || quote->second.rubTenThousandths <= 0
            || quote->second.nominal <= 0) {
            throw std::invalid_argument("Incomplete exchange rate snapshot");
        }
    }
}

bool ExchangeRates::canConvert(Currency from, Currency to) const noexcept
{
    return from == to || available();
}

ExchangeRate ExchangeRates::rate(Currency from, Currency to) const
{
    if (from == to) return ExchangeRate::customRatio(from, to, 1, 1);
    if (!available()) throw std::runtime_error("Нет сохранённых курсов валют");

    const auto quote = [this](Currency currency) {
        return currency.code() == "RUB" ? Quote{10000, 1}
            : quotes_.at(std::string(currency.code()));
    };
    const auto units = [](Currency currency) {
        qint64 result = 1;
        for (int i = 0; i < currency.decimalPlaces(); ++i) result *= 10;
        return result;
    };
    const auto source = quote(from);
    const auto target = quote(to);
    std::array<qint64, 3> numerators{source.rubTenThousandths, target.nominal, units(to)};
    std::array<qint64, 3> denominators{target.rubTenThousandths, source.nominal, units(from)};
    // Сокращаем множители до умножения, чтобы не терять точность и диапазон.
    for (auto& n : numerators) {
        for (auto& d : denominators) {
            const auto divisor = std::gcd(n, d);
            n /= divisor;
            d /= divisor;
        }
    }
    const auto product = [](const auto& factors) {
        qint64 result = 1;
        for (const auto factor : factors) {
            if (qMulOverflow(result, factor, &result)) {
                throw std::overflow_error("Exchange rate overflow");
            }
        }
        return result;
    };
    return ExchangeRate::customRatio(from, to, product(numerators), product(denominators));
}

} // namespace core::model
