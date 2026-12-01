#pragma once

#include "Account.h"
#include "Category.h"
#include "Operation.h"
#include "ExchangeRates.h"
#include "SavingsTerms.h"
#include "DepositTerms.h"
#include "CryptoAccountState.h"
#include <QHash>

#include <QString>
#include <QUuid>

#include <vector>

namespace core::db {

class Database final
{
public:
    explicit Database(const QString& filePath);
    ~Database();

    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    [[nodiscard]] core::model::ExchangeRates loadExchangeRates(QDate notAfter) const;
    void saveExchangeRates(const core::model::ExchangeRates& rates);
    void beginTransaction();
    void commitTransaction();
    void rollbackTransaction() noexcept;
    void saveSavingsTerms(const QUuid& id, const core::model::SavingsTerms& terms);
    QHash<QUuid, core::model::SavingsTerms> loadSavingsTerms() const;

    void saveDepositTerms(const QUuid& id, const core::model::DepositTerms& terms);
    QHash<QUuid, core::model::DepositTerms> loadDepositTerms() const;

    void saveAccount(const core::model::Account& account);
    void saveCategory(const core::model::Category& category);
    void saveOperation(const core::model::Operation& operation);

    [[nodiscard]]
    std::vector<core::model::Account> loadAccounts() const;

    [[nodiscard]]
    std::vector<core::model::Category> loadCategories() const;

    [[nodiscard]]
    std::vector<core::model::Operation> loadOperations() const;

    void removeAccount(const QUuid& id);
    void removeCategory(const QUuid& id);
    void removeOperation(const QUuid& id);

    QHash<QUuid, core::model::CryptoAccountState> loadCryptoStates() const;

    bool claimCryptoUpdate(
        const QUuid& accountId,
        qint64 nowMs,
        qint64 minimumIntervalMs
    );

    void saveCryptoBalance(
        const QUuid& accountId,
        const QString& balanceUsd,
        qint64 updatedAtMs
    );

private:
    void createTables();
    void migrateSavings();
    void migrateDeposits();
    void migrateCrypto();
};

} // namespace core::db