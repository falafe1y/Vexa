#pragma once

#include "Account.h"
#include "Operation.h"
#include "SavingsTerms.h"

namespace core::model {

struct SavingsPayment {
    QDate date;
    qint64 amountMinor = 0;
    bool operator==(const SavingsPayment&) const = default;
};

class SavingsCalculator final
{
public:
    // today — граница: завершены дни строго до неё. Входные операции не меняются.
    static std::vector<SavingsPayment> payments(const Account& account, const SavingsTerms& terms,
                                               const std::vector<Operation>& operations, QDate today);
};

} // namespace core::model
