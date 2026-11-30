#pragma once

#include "Money.h"

#include <QString>
#include <QUuid>

namespace core::model {

enum class AccountType
{
    Cash = 0,
    DebitCard = 1,
    CreditCard = 2,
    Savings = 3,
    Deposit = 4,
    Bybit = 5
};

// запрет на наследование
class Account final
{
public:
    Account(
        QUuid id,
        const QString& name,
        AccountType type,
        Money openingBalance,
        bool archived = false);

    Account(
        QUuid id,
        const QString& name,
        AccountType type,
        Money openingBalance,
        Money creditLimit,
        bool archived = false,
        bool includeDebtInTotal = true);

    [[nodiscard]] QUuid id() const noexcept
    {
        return id_;
    }

    [[nodiscard]] const QString& name() const noexcept
    {
        return name_;
    }

    [[nodiscard]] AccountType type() const noexcept
    {
        return type_;
    }

    [[nodiscard]] Money openingBalance() const noexcept
    {
        return openingBalance_;
    }

    [[nodiscard]] Money creditLimit() const noexcept
    {
        return creditLimit_;
    }

    [[nodiscard]] bool includesDebtInTotal() const noexcept
    {
        return includeDebtInTotal_;
    }

    [[nodiscard]] Currency currency() const noexcept
    {
        return openingBalance_.currency();
    }

    [[nodiscard]] int assetClass() const noexcept
    {
        switch (type_) {
        case AccountType::Bybit:
            return 1; // Криптовалюта

        case AccountType::Savings:
        case AccountType::Deposit:
            return 2; // Инвестиции

        default:
            return 0;
        }
    }

    [[nodiscard]] bool isArchived() const noexcept
    {
        return archived_;
    }

    // счет удален, но для корректности истории он по сути просто скрывается
    void archive() noexcept
    {
        archived_ = true;
    }


private:
    QUuid id_;
    QString name_;
    AccountType type_;
    Money openingBalance_;
    Money creditLimit_;
    bool archived_;
    bool includeDebtInTotal_;
};

} // namespace core::model