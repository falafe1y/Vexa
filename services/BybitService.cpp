#include "BybitService.h"

#include "AccountService.h"
#include "Currency.h"
#include "Database.h"
#include "Ledger.h"

#include <stdexcept>

namespace services {

void BybitService::requireActiveAccount(
    const QUuid& accountId) const
{
    const auto& account = ledger_.account(accountId);

    if (account.type() != core::model::AccountType::Bybit) {
        throw std::invalid_argument("Это не счёт Bybit");
    }

    if (account.isArchived()) {
        throw std::invalid_argument("Счёт Bybit архивирован");
    }

    if (account.currency() != core::model::Currency::fromCode("USD")) {
        throw std::invalid_argument(
            "Исходная валюта счёта Bybit должна быть USD"
        );
    }
}

QUuid BybitService::create(const QString& name)
{
    AccountService accounts{database_, ledger_};

    // Баланс из API хранится отдельно от начального остатка.
    return accounts.create(
        name,
        core::model::AccountType::Bybit,
        QStringLiteral("USD"),
        0
    );
}

QUuid BybitService::rename(
    const QUuid& accountId,
    const QString& name)
{
    requireActiveAccount(accountId);

    const auto& account = ledger_.account(accountId);
    AccountService accounts{database_, ledger_};

    return accounts.update(
        accountId,
        name,
        account.type(),
        QStringLiteral("USD"),
        account.openingBalance().minorUnits(),
        account.creditLimit().minorUnits(),
        account.includesDebtInTotal()
        );
}

QHash<QUuid, core::model::CryptoAccountState>
BybitService::loadStates() const
{
    const auto saved = database_.loadCryptoStates();

    QHash<QUuid, core::model::CryptoAccountState> result;

    for (const auto& account : ledger_.accounts()) {
        if (account.type() != core::model::AccountType::Bybit
            || account.isArchived()) {
            continue;
        }

        // Для нового счёта баланс пока неизвестен.
        auto state = saved.value(account.id());
        state.accountId = account.id();

        result.insert(account.id(), state);
    }

    return result;
}

bool BybitService::claimUpdate(
    const QUuid& accountId,
    qint64 nowMs)
{
    requireActiveAccount(accountId);

    constexpr qint64 minimumIntervalMs = 30 * 60 * 1000;

    return database_.claimCryptoUpdate(
        accountId,
        nowMs,
        minimumIntervalMs
        );
}

void BybitService::saveBalance(
    const QUuid& accountId,
    const QString& balanceUsd,
    qint64 updatedAtMs)
{
    requireActiveAccount(accountId);

    database_.saveCryptoBalance(
        accountId,
        balanceUsd,
        updatedAtMs
        );
}

} // namespace services