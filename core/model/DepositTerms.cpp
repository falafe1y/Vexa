#include "DepositTerms.h"
#include <algorithm>
#include <stdexcept>

namespace core::model {
namespace {
int months(DepositPayout payout)
{
    return payout == DepositPayout::Monthly ? 1 : payout == DepositPayout::Quarterly ? 3 : 12;
}
}
DepositTerms::DepositTerms(QDate opened, QDate first, QDate maturity, DepositPayout payout,
    bool replenish, bool withdraw, bool capitalize, QUuid recipient, std::vector<SavingsRate> rates)
    : opened_(opened), first_(first), maturity_(maturity), payout_(payout), replenish_(replenish),
      withdraw_(withdraw), capitalize_(capitalize), recipient_(recipient), rates_(std::move(rates))
{
    if (!opened.isValid() || !first.isValid() || static_cast<int>(payout) < 0 || static_cast<int>(payout) > 4
        || (maturity.isValid() && (maturity < opened || first > maturity))
        || (payout == DepositPayout::AtMaturity && (!maturity.isValid() || first != maturity))
        || (capitalize && !recipient.isNull()) || (!capitalize && recipient.isNull()) || rates_.empty())
        throw std::invalid_argument("Проверьте даты, частоту выплат и счёт получения процентов");
    if (!accrualStart().isValid() || accrualStart().year() < 1900)
        throw std::invalid_argument("Недопустимая дата первой выплаты");
    QDate previous;
    for (const auto& rate : rates_) {
        if (!rate.from.isValid() || rate.from < accrualStart() || (previous.isValid() && rate.from <= previous)
            || rate.annualUnits < 0 || rate.annualUnits > 1000000000000LL)
            throw std::invalid_argument("Неверная ставка вклада или дата её изменения");
        previous = rate.from;
    }
    if (rates_.front().from != accrualStart()) throw std::invalid_argument("Нет начальной ставки вклада");
}
QDate DepositTerms::accrualStart() const
{
    return periodStart(opened_, first_, payout_);
}
QDate DepositTerms::periodStart(QDate opened, QDate first, DepositPayout payout)
{
    if (payout == DepositPayout::AtMaturity) return opened;
    return payout == DepositPayout::Daily ? first.addDays(-1) : first.addMonths(-months(payout));
}
QDate DepositTerms::maturityFromTerm(QDate opened, int term, QDate custom)
{
    constexpr int lengths[] = {0, 1, 3, 6, 12, 36, 0};
    if (term < 0 || term > 6) throw std::invalid_argument("Неверный срок вклада");
    return term == 0 ? custom : term == 6 ? QDate{} : opened.addMonths(lengths[term]);
}
QDate DepositTerms::paymentDate(int index) const
{
    if (index < 0) return {};
    if (payout_ == DepositPayout::AtMaturity) return index == 0 ? maturity_ : QDate{};
    return payout_ == DepositPayout::Daily ? first_.addDays(index) : first_.addMonths(months(payout_) * index);
}
qint64 DepositTerms::annualRate(QDate day) const
{
    const auto it = std::upper_bound(rates_.begin(), rates_.end(), day,
        [](QDate date, const SavingsRate& rate) { return date < rate.from; });
    return it == rates_.begin() ? rates_.front().annualUnits : std::prev(it)->annualUnits;
}
DepositTerms DepositTerms::withRate(QDate date, qint64 units) const
{
    date = std::max(date, accrualStart());
    auto rates = rates_;
    const auto it = std::lower_bound(rates.begin(), rates.end(), date,
        [](const SavingsRate& rate, QDate day) { return rate.from < day; });
    if (it != rates.end() && it->from == date) it->annualUnits = units;
    else rates.insert(it, {date, units});
    return {opened_, first_, maturity_, payout_, replenish_, withdraw_, capitalize_, recipient_, std::move(rates)};
}
bool DepositTerms::sameContract(const DepositTerms& o) const
{
    return opened_ == o.opened_ && first_ == o.first_ && maturity_ == o.maturity_ && payout_ == o.payout_
        && replenish_ == o.replenish_ && withdraw_ == o.withdraw_ && capitalize_ == o.capitalize_ && recipient_ == o.recipient_;
}
} // namespace core::model
