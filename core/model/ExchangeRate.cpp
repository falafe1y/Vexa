#include "ExchangeRate.h"

#include <QtNumeric>

#include <numeric>
#include <stdexcept>
#include <string_view>

namespace core::model {

Money ExchangeRate::convert(Money amount) const
{
    if (amount.currency() != from_) {
        throw std::invalid_argument("Amount currency must match the exchange rate");
    }

    const qint64 units = amount.minorUnits();
    qint64 whole = 0;
    qint64 scaledRemainder = 0;

    if (qMulOverflow(units / denominator_, numerator_, &whole) ||
        qMulOverflow(units % denominator_, numerator_, &scaledRemainder)) {
        throw std::overflow_error("Currency conversion overflow");
    }

    qint64 fractional = scaledRemainder / denominator_;
    const qint64 remainder = scaledRemainder % denominator_;
    const qint64 roundingThreshold = denominator_ / 2 + denominator_ % 2;

    if (remainder >= roundingThreshold) {
        ++fractional;
    } else if (remainder <= -roundingThreshold) {
        --fractional;
    }

    return Money::fromMinorUnits(whole, to_)
           + Money::fromMinorUnits(fractional, to_);
}

ExchangeRate ExchangeRate::customRatio(Currency from, Currency to, qint64 numerator, qint64 denominator)
{
    if (numerator <= 0 || denominator <= 0) {
        throw std::invalid_argument(
            "Exchange rate numerator and denominator must be positive"
            );
    }

    if (from == to && numerator != denominator) {
        throw std::invalid_argument(
            "Exchange rate for the same currency must be one"
            );
    }

    const qint64 divisor = std::gcd(numerator, denominator);

    return ExchangeRate{
        from,
        to,
        numerator / divisor,
        denominator / divisor
    };
}

} // namespace core::model