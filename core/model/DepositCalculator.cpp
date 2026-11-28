#include "DepositCalculator.h"
#include <QtNumeric>
#include <algorithm>
#include <map>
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

std::vector<SavingsPayment> DepositCalculator::payments(const Account& account, const DepositTerms& terms,
    const std::vector<Operation>& operations, QDate today)
{
    if (account.type() != AccountType::Deposit || !today.isValid())
        throw std::invalid_argument("Неверный вклад или дата расчёта");
    struct Entry { QDate date; qint64 amount; };
    std::vector<Entry> entries;
    std::map<QDate, qint64> paid;
    for (const auto& op : operations) {
        if (op.depositAccountId() == account.id()) {
            const auto* income = std::get_if<Operation::Income>(&op.details());
            if (!income || !paid.emplace(op.date(), income->amount.minorUnits()).second)
                throw std::invalid_argument("Повторная или неверная выплата по вкладу");
            continue;
        }
        const auto change = delta(op, account.id());
        if (!change) continue;
        if (op.date() < terms.opened() || op.date() > today)
            throw std::invalid_argument("Дата операции вне периода работы вклада");
        const bool active = !terms.maturity().isValid() || op.date() < terms.maturity();
        if (active && ((change > 0 && !terms.replenishable()) || (change < 0 && !terms.withdrawable())))
            throw std::invalid_argument(change > 0 ? "Пополнение вклада запрещено его условиями"
                                                  : "Снятие со вклада запрещено его условиями");
        entries.push_back({op.date(), change});
    }
    std::stable_sort(entries.begin(), entries.end(), [](const Entry& a, const Entry& b) { return a.date < b.date; });
    qint64 balance = account.openingBalance().minorUnits();
    std::size_t pos = 0;
    const auto apply = [&](QDate date, qint64& minimum) {
        while (pos < entries.size() && entries[pos].date <= date) {
            balance = add(balance, entries[pos++].amount);
            if (balance < 0) throw std::invalid_argument("На вкладе недостаточно средств");
            minimum = std::min(minimum, balance);
        }
    };
    const auto start = terms.accrualStart();
    qint64 minimum = balance;
    apply(start.addDays(-1), minimum);
    const auto stop = terms.maturity().isValid() ? std::min(today, terms.maturity()) : today;
    int period = 0;
    QDate next = terms.paymentDate(period);
    Accrual accrued;
    std::vector<SavingsPayment> result;
    for (auto day = start; day < stop; day = day.addDays(1)) {
        minimum = balance;
        apply(day, minimum);
        accrued.accrue(minimum, terms.annualRate(day), day);
        const auto boundary = day.addDays(1);
        if (boundary == next || boundary == terms.maturity()) {
            auto amount = accrued.pay();
            accrued = Accrual{};
            if (const auto it = paid.find(boundary); it != paid.end()) amount = it->second;
            else if (amount > 0) result.push_back({boundary, amount});
            if (terms.capitalized()) balance = add(balance, amount);
            next = terms.paymentDate(++period);
        }
    }
    // После окончания срока счёт остаётся обычным хранилищем денег; доход не растёт.
    minimum = balance;
    apply(today, minimum);
    return result;
}
} // namespace core::model
