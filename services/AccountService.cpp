#include "AccountService.h"

#include "Currency.h"
#include "Database.h"
#include "Ledger.h"
#include "Money.h"
#include <stdexcept>

namespace services {

QUuid AccountService::create(
    const QString& name,
    core::model::AccountType type,
    const QString& currencyCode,
    qint64 openingBalanceMinor,
    qint64 creditLimitMinor, bool includeDebtInTotal)
{
    if (type == core::model::AccountType::Savings || type == core::model::AccountType::Deposit)
        throw std::invalid_argument("Укажите условия накопительного счёта");
    const auto currency =
        core::model::Currency::fromCode(
            currencyCode.toStdString()
            );

    const core::model::Account account{
        QUuid::createUuid(),
        name,
        type,

        core::model::Money::fromMinorUnits(
            openingBalanceMinor,
            currency
            ),

        core::model::Money::fromMinorUnits(
            creditLimitMinor,
            currency
            ),
        false,
        includeDebtInTotal
    };

    auto candidate = ledger_;
    candidate.addAccount(account);

    database_.saveAccount(account);

    ledger_.swap(candidate);

    return account.id();
}

QUuid AccountService::update(const QUuid& id, const QString& name,
    core::model::AccountType type, const QString& currencyCode,
    qint64 openingBalanceMinor, qint64 creditLimitMinor, bool includeDebtInTotal)
{
    const auto& old = ledger_.account(id);
    if (old.type() == core::model::AccountType::Deposit || type == core::model::AccountType::Deposit)
        throw std::invalid_argument("Используйте форму редактирования вклада");
    const auto currency = core::model::Currency::fromCode(currencyCode.toStdString());
    const core::model::Account updated{id, name, type,
        core::model::Money::fromMinorUnits(openingBalanceMinor, currency),
        core::model::Money::fromMinorUnits(creditLimitMinor, currency),
        old.isArchived(), includeDebtInTotal};
    ledger_.validateAccountUpdate(updated);
    database_.saveAccount(updated);
    ledger_.applyAccountUpdate(updated);
    return id;
}

} // namespace services
