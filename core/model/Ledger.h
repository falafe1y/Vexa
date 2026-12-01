#pragma once

#include "Account.h"
#include "Category.h"
#include "Operation.h"
#include "ExchangeRates.h"
#include "SavingsTerms.h"
#include "DepositTerms.h"

#include <QHash>
#include <QUuid>
#include <vector>
#include <cstddef>
#include <utility>

namespace core::model {

// запрет на наследование
class Ledger final
{
public:
    [[nodiscard]] static Ledger fromStoredData(
                                            const std::vector<Account>& accounts,
                                            const std::vector<Category>& categories,
                                            const std::vector<Operation>& operations
                                            );
    void setExchangeRates(ExchangeRates rates) { rates_ = std::move(rates); }
    [[nodiscard]] const ExchangeRates& exchangeRates() const noexcept { return rates_; }

    void setSavingsTerms(const QUuid& id, SavingsTerms terms);
    const QHash<QUuid, SavingsTerms>& savingsTerms() const noexcept { return savings_; }

    void setDepositTerms(const QUuid& id, DepositTerms terms);
    const QHash<QUuid, DepositTerms>& depositTerms() const noexcept { return deposits_; }

    void closeSavings(const QUuid& id, QDate date);
    void addAccount(const Account& account);
    void validateAccountUpdate(const Account& replacement) const;
    void applyAccountUpdate(const Account& replacement);
    void addCategory(const Category& category);
    void validateCategoryUpdate(const Category& replacement) const;
    void applyCategoryUpdate(const Category& replacement);
    void addOperation(const Operation& operation);
    void validateOperationUpdate(const Operation& replacement) const;
    void applyOperationUpdate(const Operation& replacement);

    [[nodiscard]] std::vector<Account> accounts() const;
    [[nodiscard]] std::vector<Category> categories() const;

    [[nodiscard]] Money balance(const QUuid& accountId) const;
    [[nodiscard]] Money availableBalance(const QUuid& accountId) const;
    [[nodiscard]] Money debt(const QUuid& accountId) const;
    [[nodiscard]] Money totalBalance(Currency targetCurrency, int assetClass = -1) const;

    [[nodiscard]] qint64 accountCount() const noexcept
    {
        return static_cast<qint64>(accounts_.size());
    }

    [[nodiscard]] qint64 categoryCount() const noexcept
    {
        return static_cast<qint64>(categories_.size());
    }

    [[nodiscard]] qint64 operationCount() const noexcept
    {
        return static_cast<qint64>(operations_.size());
    }

    // вернуть операцию по ее позиции в журнале
    [[nodiscard]] const Operation& operationAt(std::size_t index) const
    {
        return operations_.at(index);
    }

    [[nodiscard]] const Account& account(const QUuid& id) const
    {
        return requireAccount(id);
    }

    [[nodiscard]] const Category& category(const QUuid& id) const;

    [[nodiscard]] bool isAccountUsed(const QUuid& id) const;
    [[nodiscard]] bool isCategoryUsed(const QUuid& id) const;

    void archiveAccount(const QUuid& id);
    void archiveCategory(const QUuid& id);

    void removeAccount(const QUuid& id);
    void removeCategory(const QUuid& id);
    void removeOperation(const QUuid& id);

    //
    void swap(Ledger& other) noexcept;

private:
    [[nodiscard]] const Account& requireAccount(const QUuid& accountId) const;

    void checkCategory(const QUuid& categoryId, CategoryType expectedType, bool allowArchived = false) const;
    void checkAccountChange(const QUuid& accountId, const Operation::Details& details) const;

    QHash<QUuid, Account> accounts_;
    QHash<QUuid, Category> categories_;
    std::vector<Operation> operations_;
    ExchangeRates rates_;
    QHash<QUuid, SavingsTerms> savings_;
    QHash<QUuid, DepositTerms> deposits_;
};

} // namespace core::model