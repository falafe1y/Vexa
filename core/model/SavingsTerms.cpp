#include "SavingsTerms.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace core::model {

SavingsTerms::SavingsTerms(QDate start, SavingsPayout payout, SavingsBasis basis, int paymentDay,
                         std::vector<SavingsRate> rates, QDate closed)
    : start_(start), payout_(payout), basis_(basis), paymentDay_(paymentDay),
      rates_(std::move(rates)), closed_(closed)
{
    if (!start.isValid() || paymentDay < 1 || paymentDay > 31 || rates_.empty()
        || (closed.isValid() && closed < start)
        || (payout != SavingsPayout::Daily && payout != SavingsPayout::Monthly)
        || (basis != SavingsBasis::DailyMinimum && basis != SavingsBasis::PeriodMinimum)
        || (payout == SavingsPayout::Daily && basis != SavingsBasis::DailyMinimum)) {
        throw std::invalid_argument("Неверные условия накопительного счёта");
    }
    QDate previous;
    for (const auto& rate : rates_) {
        if (!rate.from.isValid() || rate.from < start || (previous.isValid() && rate.from <= previous)
            || rate.annualUnits < 0 || rate.annualUnits > 1000000000000LL) {
            throw std::invalid_argument("Неверная годовая ставка или дата её изменения");
        }
        previous = rate.from;
    }
    if (rates_.front().from != start) throw std::invalid_argument("Нет начальной ставки счёта");
}

qint64 SavingsTerms::annualRate(QDate day) const
{
    const auto it = std::upper_bound(rates_.begin(), rates_.end(), day,
        [](QDate date, const SavingsRate& rate) { return date < rate.from; });
    return it == rates_.begin() ? 0 : std::prev(it)->annualUnits;
}

SavingsTerms SavingsTerms::withRate(QDate day, qint64 annualUnits) const
{
    auto rates = rates_;
    const auto it = std::lower_bound(rates.begin(), rates.end(), day,
        [](const SavingsRate& rate, QDate date) { return rate.from < date; });
    if (it != rates.end() && it->from == day) it->annualUnits = annualUnits;
    else rates.insert(it, {day, annualUnits});
    return {start_, payout_, basis_, paymentDay_, std::move(rates), closed_};
}

SavingsTerms SavingsTerms::close(QDate day) const
{
    return {start_, payout_, basis_, paymentDay_, rates_, day};
}

bool SavingsTerms::sameContract(const SavingsTerms& other) const noexcept
{
    return start_ == other.start_ && payout_ == other.payout_ && basis_ == other.basis_
        && paymentDay_ == other.paymentDay_ && closed_ == other.closed_;
}

} // namespace core::model
