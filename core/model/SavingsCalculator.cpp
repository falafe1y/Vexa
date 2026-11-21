#include "SavingsCalculator.h"

#include <QtNumeric>
#include <algorithm>
#include <limits>
#include <stdexcept>

namespace core::model {
namespace {
qint64 add(qint64 a, qint64 b)
{
    qint64 result;
    if (qAddOverflow(a, b, &result)) throw std::overflow_error("Слишком большая сумма процентов");
    return result;
}

qint64 multiply(qint64 a, qint64 b)
{
    qint64 result;
    if (qMulOverflow(a, b, &result)) throw std::overflow_error("Слишком большая сумма процентов");
    return result;
}

// Точное умножение с делением без промежуточного переполнения, также для MSVC.
std::pair<qint64, qint64> divideProduct(qint64 amount, qint64 n, qint64 d)
{
    qint64 whole = multiply(amount, n / d);
    n %= d;
    qint64 q = 0, r = 0;
    for (int bit = 62; bit >= 0; --bit) {
        q = multiply(q, 2);
        r = r * 2 + (((amount >> bit) & 1) ? n : 0);
        q = add(q, r / d);
        r %= d;
    }
    return {add(whole, q), r};
}

class Accrual {
    // Общий знаменатель для обычных и високосных лет и точности годовой ставки.
    static constexpr qint64 denominator = 1000000LL * 365 * 366;
    qint64 whole_ = 0;
    qint64 remainder_ = 0;
public:
    void accrue(qint64 minimum, qint64 annualUnits, QDate day) {
        const auto n = multiply(annualUnits, (365 * 366) / (QDate::isLeapYear(day.year()) ? 366 : 365));
        const auto [whole, remainder] = divideProduct(minimum, n, denominator);
        whole_ = add(whole_, whole);
        remainder_ += remainder;
        if (remainder_ >= denominator) {
            whole_ = add(whole_, 1);
            remainder_ -= denominator;
        }
    }
    qint64 pay() {
        const auto payment = add(whole_, remainder_ >= denominator / 2 ? 1 : 0);
        remainder_ -= (payment - whole_) * denominator;
        whole_ = 0;
        return payment;
    }
};

QDate nextMonthly(QDate after, int anchor)
{
    QDate month(after.year(), after.month(), 1);
    auto result = QDate(month.year(), month.month(), std::min(anchor, month.daysInMonth()));
    if (result <= after) {
        month = month.addMonths(1);
        result = QDate(month.year(), month.month(), std::min(anchor, month.daysInMonth()));
    }
    return result;
}

qint64 delta(const Operation& operation, const QUuid& account)
{
    if (const auto* income = std::get_if<Operation::Income>(&operation.details()))
        return income->accountId == account ? income->amount.minorUnits() : 0;
    if (const auto* expense = std::get_if<Operation::Expense>(&operation.details()))
        return expense->accountId == account ? -expense->amount.minorUnits() : 0;
    const auto& transfer = std::get<Operation::Transfer>(operation.details());
    if (transfer.fromAccountId == account) return -transfer.sentAmount.minorUnits();
    return transfer.toAccountId == account ? transfer.receivedAmount.minorUnits() : 0;
}
} // namespace

std::vector<SavingsPayment> SavingsCalculator::payments(const Account& account, const SavingsTerms& terms,
                                                      const std::vector<Operation>& operations, QDate today)
{
    if (account.type() != AccountType::Savings || !today.isValid())
        throw std::invalid_argument("Неверный накопительный счёт или дата расчёта");
    struct Entry { QDate day; qint64 amount; };
    std::vector<Entry> entries;
    for (const auto& operation : operations) {
        if (operation.isSavingsInterest()) continue;
        const auto amount = delta(operation, account.id());
        if (amount == 0) continue;
        if (operation.date() < terms.start() || operation.date() > today
            || (terms.closed().isValid() && operation.date() > terms.closed()))
            throw std::invalid_argument("Дата операции вне срока работы накопительного счёта");
        entries.push_back({operation.date(), amount});
    }
    std::stable_sort(entries.begin(), entries.end(), [](const Entry& a, const Entry& b) { return a.day < b.day; });
    qint64 balance = account.openingBalance().minorUnits();
    qint64 periodMinimum = balance;
    QDate periodStart = terms.start();
    std::size_t position = 0;
    auto next = terms.payout() == SavingsPayout::Daily ? terms.start().addDays(1)
                                                       : nextMonthly(terms.start(), terms.paymentDay());
    const auto stop = terms.closed().isValid() ? std::min(today, terms.closed()) : today;
    Accrual accrued;
    std::vector<SavingsPayment> result;
    const auto apply = [&](QDate day, qint64& minimum) {
        while (position < entries.size() && entries[position].day == day) {
            balance = add(balance, entries[position++].amount);
            if (balance < 0) throw std::invalid_argument("На накопительном счёте недостаточно средств");
            minimum = std::min(minimum, balance);
        }
    };
    for (auto day = terms.start(); day < stop; day = day.addDays(1)) {
        qint64 dailyMinimum = balance;
        apply(day, dailyMinimum);
        periodMinimum = std::min(periodMinimum, dailyMinimum);
        if (terms.basis() == SavingsBasis::DailyMinimum)
            accrued.accrue(dailyMinimum, terms.annualRate(day), day);
        const auto boundary = day.addDays(1);
        const bool final = terms.closed().isValid() && boundary == terms.closed();
        if (boundary == next || final) {
            if (terms.basis() == SavingsBasis::PeriodMinimum)
                for (auto date = periodStart; date < boundary; date = date.addDays(1))
                    accrued.accrue(periodMinimum, terms.annualRate(date), date);
            const auto amount = accrued.pay();
            if (amount > 0) result.push_back({boundary, amount});
            balance = add(balance, amount); // Выплаченные проценты работают со следующего дня расчёта.
            periodMinimum = balance;
            periodStart = boundary;
            next = terms.payout() == SavingsPayout::Daily ? boundary.addDays(1)
                                                        : nextMonthly(boundary, terms.paymentDay());
        }
    }
    // Проверяем и сегодняшние списания, хотя проценты за сегодня ещё не выплачены.
    qint64 minimum = balance;
    apply(stop, minimum);
    if (position != entries.size()) throw std::invalid_argument("Операция после закрытия накопительного счёта");
    return result;
}

} // namespace core::model
