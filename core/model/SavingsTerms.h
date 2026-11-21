#pragma once

#include <QDate>
#include <QtTypes>
#include <vector>

namespace core::model {

enum class SavingsPayout { Daily = 0, Monthly = 1 };
enum class SavingsBasis { DailyMinimum = 0, PeriodMinimum = 1 };

struct SavingsRate {
    QDate from;
    qint64 annualUnits = 0; // 13,5 % годовых = 135000, одна единица = 0,0001 %.
    bool operator==(const SavingsRate&) const = default;
};

class SavingsTerms final
{
public:
    SavingsTerms(QDate start, SavingsPayout payout, SavingsBasis basis, int paymentDay,
                 std::vector<SavingsRate> rates, QDate closed = {});
    QDate start() const noexcept { return start_; }
    QDate closed() const noexcept { return closed_; }
    SavingsPayout payout() const noexcept { return payout_; }
    SavingsBasis basis() const noexcept { return basis_; }
    int paymentDay() const noexcept { return paymentDay_; }
    const std::vector<SavingsRate>& rates() const noexcept { return rates_; }
    qint64 annualRate(QDate day) const;
    SavingsTerms withRate(QDate day, qint64 annualUnits) const;
    SavingsTerms close(QDate day) const;
    bool sameContract(const SavingsTerms& other) const noexcept;

private:
    QDate start_;
    SavingsPayout payout_;
    SavingsBasis basis_;
    int paymentDay_;
    std::vector<SavingsRate> rates_;
    QDate closed_;
};

} // namespace core::model
