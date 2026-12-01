#pragma once

#include "SavingsTerms.h"
#include <QUuid>

namespace core::model {

enum class DepositPayout { Daily = 0, Monthly = 1, Quarterly = 2, Yearly = 3, AtMaturity = 4 };

class DepositTerms final
{
public:
    DepositTerms(QDate opened, QDate firstPayment, QDate maturity, DepositPayout payout,
                 bool replenishable, bool withdrawable, bool capitalized, QUuid recipient,
                 std::vector<SavingsRate> rates);
    QDate opened() const { return opened_; }
    QDate firstPayment() const { return first_; }
    QDate maturity() const { return maturity_; }
    DepositPayout payout() const { return payout_; }
    bool replenishable() const { return replenish_; }
    bool withdrawable() const { return withdraw_; }
    bool capitalized() const { return capitalize_; }
    QUuid recipient() const { return recipient_; }
    const std::vector<SavingsRate>& rates() const { return rates_; }
    QDate accrualStart() const;
    static QDate periodStart(QDate opened, QDate first, DepositPayout payout);
    static QDate maturityFromTerm(QDate opened, int term, QDate custom = {});
    QDate paymentDate(int index) const;
    qint64 annualRate(QDate date) const;
    DepositTerms withRate(QDate date, qint64 units) const;
    bool sameContract(const DepositTerms& other) const;
private:
    QDate opened_, first_, maturity_;
    DepositPayout payout_;
    bool replenish_, withdraw_, capitalize_;
    QUuid recipient_;
    std::vector<SavingsRate> rates_;
};
} // namespace core::model
