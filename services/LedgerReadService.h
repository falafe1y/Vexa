#pragma once

#include "ReadData.h"
#include "CryptoAccountState.h"

#include <utility>

namespace core::model {
class Ledger;
class Operation;
class Account;
}

namespace services {

class LedgerReadService final
{
public:
    explicit LedgerReadService(
        const core::model::Ledger& ledger,
        core::model::CryptoAccountStates cryptoStates = {})
        : ledger_(ledger), cryptoStates_(std::move(cryptoStates))
    {
    }

    [[nodiscard]]
    AccountList accounts() const;

    [[nodiscard]] core::model::Money totalBalance(
        core::model::Currency currency, int assetClass = -1) const;

    [[nodiscard]]
    CategoryList categories() const;

    [[nodiscard]] OperationPage operations(
        qint64 offset,
        qint64 limit,
        const OperationFilter& filter = {},
        const QString& baseCurrencyCode = QStringLiteral("RUB")
        ) const;

    [[nodiscard]]
    ExpenseSummary expenseSummary(core::model::Currency currency) const;

private:
    const core::model::Ledger& ledger_;
    core::model::CryptoAccountStates cryptoStates_;

    [[nodiscard]] core::model::Money accountBalance(const core::model::Account& account) const;

    [[nodiscard]] OperationData makeOperationData(
        const core::model::Operation& operation
        ) const;
};

} // namespace services
