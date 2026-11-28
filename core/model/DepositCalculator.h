#pragma once
#include "DepositTerms.h"
#include "SavingsCalculator.h"

namespace core::model {
class DepositCalculator final
{
public:
    // Возвращает только ещё не проведённые выплаты. Проведённые суммы неизменны.
    static std::vector<SavingsPayment> payments(const Account& account, const DepositTerms& terms,
        const std::vector<Operation>& operations, QDate today);
};
}
