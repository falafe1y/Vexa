#pragma once

#include "Account.h"
#include "Category.h"
#include "ReadData.h"
#include "ExchangeRates.h"
#include "SavingsTerms.h"
#include "DepositTerms.h"
#include "CryptoAccountState.h"

#include <QDate>
#include <QObject>
#include <QString>
#include <QThread>
#include <QUuid>
#include <QtTypes>

#include <functional>
#include <memory>

namespace services {

class BybitService;

class LedgerService final : public QObject
{
    Q_OBJECT

public:
    explicit LedgerService(QObject* parent = nullptr);
    ~LedgerService() override;

    void open(const QString& filePath);

    void createDepositAccount(const QString& name, const QString& currency, qint64 amount, const core::model::DepositTerms& terms);
    void updateDepositAccount(const QUuid& id, const QString& name, qint64 annualUnits);

    void createSavingsAccount(const QString& name, const QString& currencyCode, qint64 amountMinor,
                              const core::model::SavingsTerms& terms);
    void updateSavingsAccount(const QUuid& id, const QString& name, const QString& currencyCode,
                              qint64 amountMinor, const core::model::SavingsTerms& terms);

    void createBybitAccount(const QString& name);

    void renameBybitAccount(
        const QUuid& accountId,
        const QString& name
    );

    void requestBybitStates();

    void claimBybitUpdate(const QUuid& accountId);

    void storeBybitBalance(
        const QUuid& accountId,
        const QString& balanceUsd
    );

    void synchronizeSavings(QDate today);
    void storeExchangeRates(const core::model::ExchangeRates& rates, QDate today);
    void activateExchangeRates(QDate today);
    void requestTotalBalance(const QString& currencyCode);
    void requestExpenseSummary(const QString& currencyCode);

    void createAccount(
        const QString& name,
        core::model::AccountType type,
        const QString& currencyCode,
        qint64 openingBalanceMinor,
        qint64 creditLimitMinor = 0,
        bool includeDebtInTotal = true
        );

    void createCategory(
        const QString& name,
        core::model::CategoryType type
        );

    void updateAccount(const QUuid& id, const QString& name,
        core::model::AccountType type, const QString& currencyCode,
        qint64 openingBalanceMinor, qint64 creditLimitMinor, bool includeDebtInTotal = true);
    void updateCategory(const QUuid& id, const QString& name,
        core::model::CategoryType type);
    void updateOperation(const QUuid& id, int type,
        const QUuid& accountId, const QUuid& secondaryId,
        qint64 amountMinor, QDate date, const QString& description);

    void requestAccounts();
    void requestCategories();
    void requestOperations(
            qint64 offset = 0,
            qint64 limit = 50,
            const QUuid& version = QUuid{},
            const OperationFilter& filter = {},
            const QString& baseCurrencyCode = QStringLiteral("RUB")
        );

    void addIncome(
        const QUuid& accountId,
        const QUuid& categoryId,
        qint64 amountMinor,
        QDate date,
        const QString& description
        );

    void addExpense(
        const QUuid& accountId,
        const QUuid& categoryId,
        qint64 amountMinor,
        QDate date,
        const QString& description
        );

    void transfer(
        const QUuid& fromAccountId,
        const QUuid& toAccountId,
        qint64 sentAmountMinor,
        QDate date,
        const QString& description
        );

    void removeAccount(const QUuid& id);
    void removeCategory(const QUuid& id);
    void removeOperation(const QUuid& id);

signals:
    void savingsSynchronized(QDate today);
    void savingsChanged();
    void assetBalancesReady(qint64 fiat, bool fiatAvailable, qint64 crypto, bool cryptoAvailable,
                           qint64 investment, bool investmentAvailable, const QString& currencyCode);
    void exchangeRatesChanged();
    void exchangeRateCacheReady(QDate effectiveDate);
    void totalBalanceUnavailable(const QString& currencyCode);
    void accountsReady(
        const services::AccountList& accounts
        );

    void categoriesReady(
        const services::CategoryList& categories
        );

    void operationsReady(
        const services::OperationPage& page
        );

    void expenseSummaryReady(
        const services::ExpenseSummary& summary,
        const QString& currencyCode
        );

    void requestFailed(
        const QString& requestName,
        const QString& message
        );

    void loaded(
        qint64 accountCount,
        qint64 categoryCount,
        qint64 operationCount
        );

    void totalBalanceReady(
        qint64 totalMinor,
        const QString& currencyCode
        );

    void commandSucceeded(
        const QString& commandName,
        const QUuid& entityId
        );

    void commandFailed(
        const QString& commandName,
        const QString& message
        );

    void removalCompleted(
        const QString& entityType,
        const QUuid& id,
        bool archived   // true - архивация, false - удаление из БД
        );

    void bybitStatesReady(
        const core::model::CryptoAccountStates& states
        );

    void bybitUpdateClaimed(
        const QUuid& accountId,
        bool allowed
        );

    void bybitBalanceStored(
        const QUuid& accountId,
        const QString& balanceUsd,
        qint64 updatedAtMs
        );

    void bybitFailed(
        const QUuid& accountId,
        const QString& message
        );

    void changed();

    void failed(const QString& message);

private:
    struct State;

    void executeRequest(
        const QString& requestName,
        std::function<void(const State&)> action
        );

    void executeCommand(
        const QString& commandName,
        std::function<QUuid(State&)> action
        );

    void executeBybit(
        const QUuid& accountId,
        std::function<void(BybitService&)> action
        );

    QThread databaseThread_;
    QObject* worker_ = nullptr;

    std::unique_ptr<State> state_;
};

} // namespace services
