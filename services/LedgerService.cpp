#include "LedgerService.h"
#include "LedgerReadService.h"

#include "Currency.h"
#include "Database.h"
#include "Ledger.h"
#include "AccountService.h"
#include "CategoryService.h"
#include "OperationService.h"
#include "ArchiveService.h"
#include "SavingsService.h"
#include "DepositService.h"
#include "BybitService.h"
#include <optional>

#include <QMetaObject>
#include <QTimeZone>
#include <QDateTime>

#include <exception>
#include <stdexcept>
#include <utility>

namespace services {

struct LedgerService::State
{
    core::db::Database database;
    core::model::Ledger ledger;
    QUuid historyVersion = QUuid::createUuid();

    bool synchronize(QDate today) {
        const bool savings = SavingsService(database, ledger).synchronize(today);
        const bool deposits = DepositService(database, ledger).synchronize(today);
        return savings || deposits;
    }

    explicit State(const QString& filePath)
        : database{filePath},
        ledger{
            core::model::Ledger::fromStoredData(
                database.loadAccounts(),
                database.loadCategories(),
                database.loadOperations()
                )
        }
    {
        ledger.setExchangeRates(database.loadExchangeRates(SavingsService::today()));
        const auto terms = database.loadSavingsTerms();
        for (auto it = terms.cbegin(); it != terms.cend(); ++it) ledger.setSavingsTerms(it.key(), it.value());
        for (const auto& account : ledger.accounts()) {
            if (account.type() == core::model::AccountType::Savings && !terms.contains(account.id()))
                throw std::runtime_error("В базе отсутствуют условия накопительного счёта");
        }
        const auto deposits = database.loadDepositTerms();
        for (auto it = deposits.cbegin(); it != deposits.cend(); ++it) ledger.setDepositTerms(it.key(), it.value());
        for (const auto& account : ledger.accounts())
            if (account.type() == core::model::AccountType::Deposit && !deposits.contains(account.id()))
                throw std::runtime_error("В базе отсутствуют условия вклада");
        database.beginTransaction();
        try {
            synchronize(SavingsService::today());
            database.commitTransaction();
        } catch (...) { database.rollbackTransaction(); throw; }
    }
};

LedgerService::LedgerService(QObject* parent)
    : QObject(parent),
    worker_(new QObject)
{
    qRegisterMetaType<AccountList>("services::AccountList");
    qRegisterMetaType<CategoryList>("services::CategoryList");
    qRegisterMetaType<OperationPage>("services::OperationPage");
    qRegisterMetaType<ExpenseSummary>("services::ExpenseSummary");
    qRegisterMetaType<core::model::CryptoAccountState>();
    qRegisterMetaType<core::model::CryptoAccountStates>();

    databaseThread_.setObjectName(
        QStringLiteral("VexaDatabase")
        );

    worker_->moveToThread(&databaseThread_);

    connect(
        &databaseThread_,
        &QThread::finished,
        worker_,
        &QObject::deleteLater
        );

    databaseThread_.start();
}

LedgerService::~LedgerService()
{
    // Уничтожаем журнал и закрываем БД в рабочем потоке.
    QMetaObject::invokeMethod(
        worker_,
        [this] {
            state_.reset();
        },
        Qt::BlockingQueuedConnection
        );

    databaseThread_.quit();
    databaseThread_.wait();
}

void LedgerService::open(const QString& filePath)
{
    QMetaObject::invokeMethod(
        worker_,
        [this, filePath] {
            try {
                if (state_) {
                    throw std::logic_error(
                        "Database is already open"
                        );
                }

                auto candidate =
                    std::make_unique<State>(filePath);

                const qint64 accountCount =
                    candidate->ledger.accountCount();

                const qint64 categoryCount =
                    candidate->ledger.categoryCount();

                const qint64 operationCount =
                    candidate->ledger.operationCount();

                state_ = std::move(candidate);

                emit loaded(
                    accountCount,
                    categoryCount,
                    operationCount
                    );
            } catch (const std::exception& error) {
                emit failed(
                    QString::fromUtf8(error.what())
                    );
            }
        },
        Qt::QueuedConnection
        );
}

void LedgerService::storeExchangeRates(const core::model::ExchangeRates& rates, QDate today)
{
    QMetaObject::invokeMethod(worker_, [this, rates, today] {
        try {
            if (!state_) throw std::logic_error("Database is not open");
            state_->database.saveExchangeRates(rates);
            const auto active = state_->database.loadExchangeRates(today);
            if (active != state_->ledger.exchangeRates()) {
                state_->ledger.setExchangeRates(active);
                emit exchangeRatesChanged();
            }
            emit exchangeRateCacheReady(active.date());
        } catch (const std::exception& error) {
            emit requestFailed(QStringLiteral("exchangeRates"), QString::fromUtf8(error.what()));
        }
    }, Qt::QueuedConnection);
}

void LedgerService::activateExchangeRates(QDate today)
{
    QMetaObject::invokeMethod(worker_, [this, today] {
        try {
            if (!state_) throw std::logic_error("Database is not open");
            const auto active = state_->database.loadExchangeRates(today);
            if (active != state_->ledger.exchangeRates()) {
                state_->ledger.setExchangeRates(active);
                emit exchangeRatesChanged();
            }
            emit exchangeRateCacheReady(active.date());
        } catch (const std::exception& error) {
            emit requestFailed(QStringLiteral("exchangeRates"), QString::fromUtf8(error.what()));
        }
    }, Qt::QueuedConnection);
}

void LedgerService::requestTotalBalance(const QString& currencyCode)
{
    executeRequest(QStringLiteral("totalBalance"), [this, currencyCode](const State& state) {
        const auto currency = core::model::Currency::fromCode(currencyCode.toStdString());
        const LedgerReadService reader{state.ledger, state.database.loadCryptoStates()};
        const auto total = [&](int asset) -> std::optional<qint64> {
            try { return reader.totalBalance(currency, asset).minorUnits(); }
            catch (const std::runtime_error&) { return std::nullopt; }
        };
        const auto all = total(-1), fiat = total(0), crypto = total(1), investment = total(2);
        if (all) emit totalBalanceReady(*all, currencyCode);
        else emit totalBalanceUnavailable(currencyCode);
        emit assetBalancesReady(fiat.value_or(0), fiat.has_value(), crypto.value_or(0), crypto.has_value(),
                                investment.value_or(0), investment.has_value(), currencyCode);
    });
}

void LedgerService::requestExpenseSummary(const QString& currencyCode)
{
    executeRequest(
        QStringLiteral("expenseSummary"),
        [this, currencyCode](const State& state) {
            const auto currency = core::model::Currency::fromCode(currencyCode.toStdString());
            const LedgerReadService reader{state.ledger};
            emit expenseSummaryReady(reader.expenseSummary(currency), currencyCode);
        }
        );
}

void LedgerService::createDepositAccount(const QString& name, const QString& currency, qint64 amount,
    const core::model::DepositTerms& terms)
{
    executeCommand(QStringLiteral("createAccount"), [=](State& s) {
        return DepositService(s.database,s.ledger).create(name,currency,amount,terms);
    });
}
void LedgerService::updateDepositAccount(const QUuid& id, const QString& name, qint64 units)
{
    executeCommand(QStringLiteral("updateAccount"), [=](State& s) {
        return DepositService(s.database,s.ledger).update(id,name,units,SavingsService::today());
    });
}

void LedgerService::createSavingsAccount(const QString& name, const QString& code, qint64 amount,
                                         const core::model::SavingsTerms& terms)
{
    executeCommand(QStringLiteral("createAccount"), [=](State& state) {
        return SavingsService(state.database, state.ledger).create(name, code, amount, terms);
    });
}

void LedgerService::updateSavingsAccount(const QUuid& id, const QString& name, const QString& code,
                                         qint64 amount, const core::model::SavingsTerms& terms)
{
    executeCommand(QStringLiteral("updateAccount"), [=](State& state) {
        return SavingsService(state.database, state.ledger).update(id, name, code, amount, terms);
    });
}

void LedgerService::createBybitAccount(const QString& name)
{
    executeCommand(
        QStringLiteral("createBybitAccount"),
        [name](State& state) {
            BybitService service{state.database, state.ledger};
            return service.create(name);
        }
        );
}

void LedgerService::renameBybitAccount(
    const QUuid& accountId,
    const QString& name)
{
    executeCommand(
        QStringLiteral("updateBybitAccount"),
        [accountId, name](State& state) {
            BybitService service{state.database, state.ledger};
            return service.rename(accountId, name);
        }
        );
}

void LedgerService::requestBybitStates()
{
    executeBybit({}, [this](BybitService& service) {
        emit bybitStatesReady(service.loadStates());
    });
}

void LedgerService::claimBybitUpdate(const QUuid& accountId)
{
    executeBybit(
        accountId,
        [this, accountId](BybitService& service) {
            const bool allowed = service.claimUpdate(
                accountId,
                QDateTime::currentMSecsSinceEpoch()
                );

            emit bybitUpdateClaimed(accountId, allowed);
        }
        );
}

void LedgerService::storeBybitBalance(
    const QUuid& accountId,
    const QString& balanceUsd)
{
    executeBybit(
        accountId,
        [this, accountId, balanceUsd](BybitService& service) {
            const qint64 updatedAtMs =
                QDateTime::currentMSecsSinceEpoch();

            service.saveBalance(
                accountId,
                balanceUsd,
                updatedAtMs
                );

            emit bybitBalanceStored(
                accountId,
                balanceUsd,
                updatedAtMs
                );
        }
        );
}

void LedgerService::synchronizeSavings(QDate today)
{
    QMetaObject::invokeMethod(worker_, [this, today] {
        try {
            if (!state_) throw std::logic_error("Database is not open");
            auto backup = state_->ledger;
            state_->database.beginTransaction();
            bool changed = false;
            try {
                changed = state_->synchronize(today);
                state_->database.commitTransaction();
            } catch (...) {
                state_->database.rollbackTransaction();
                state_->ledger.swap(backup);
                throw;
            }
            if (changed) { state_->historyVersion = QUuid::createUuid(); emit savingsChanged(); }
            emit savingsSynchronized(today);
        } catch (const std::exception& error) {
            emit requestFailed(QStringLiteral("savings"), QString::fromUtf8(error.what()));
        }
    }, Qt::QueuedConnection);
}

void LedgerService::createAccount(
    const QString& name,
    core::model::AccountType type,
    const QString& currencyCode,
    qint64 openingBalanceMinor,
    qint64 creditLimitMinor, bool includeDebtInTotal)
{
    executeCommand(
        QStringLiteral("createAccount"),
        [name, type, currencyCode,
         openingBalanceMinor, creditLimitMinor, includeDebtInTotal](State& state)
        {
            AccountService service{
                state.database,
                state.ledger
            };

            return service.create(
                name,
                type,
                currencyCode,
                openingBalanceMinor,
                creditLimitMinor,
                includeDebtInTotal
                );
        }
        );
}

void LedgerService::createCategory(
    const QString& name,
    core::model::CategoryType type)
{
    executeCommand(
        QStringLiteral("createCategory"),
        [name, type](State& state) {
            CategoryService service{
                state.database,
                state.ledger
            };

            return service.create(name, type);
        }
        );
}

void LedgerService::updateAccount(const QUuid& id, const QString& name,
    core::model::AccountType type, const QString& currencyCode,
    qint64 openingBalanceMinor, qint64 creditLimitMinor, bool includeDebtInTotal)
{
    executeCommand(QStringLiteral("updateAccount"),
        [id, name, type, currencyCode, openingBalanceMinor, creditLimitMinor, includeDebtInTotal](State& state) {
            AccountService service{state.database, state.ledger};
            return service.update(id, name, type, currencyCode,
                openingBalanceMinor, creditLimitMinor, includeDebtInTotal);
        });
}

void LedgerService::updateCategory(const QUuid& id, const QString& name,
    core::model::CategoryType type)
{
    executeCommand(QStringLiteral("updateCategory"),
        [id, name, type](State& state) {
            CategoryService service{state.database, state.ledger};
            return service.update(id, name, type);
        });
}

void LedgerService::updateOperation(const QUuid& id, int type,
    const QUuid& accountId, const QUuid& secondaryId,
    qint64 amountMinor, QDate date, const QString& description)
{
    executeCommand(QStringLiteral("updateOperation"),
        [id, type, accountId, secondaryId, amountMinor, date, description](State& state) {
            OperationService service{state.database, state.ledger};
            return service.update(id, type, accountId, secondaryId, amountMinor, date, description);
        });
}

void LedgerService::requestAccounts()
{
    executeRequest(
        QStringLiteral("accounts"),
        [this](const State& state) {
            LedgerReadService reader{state.ledger, state.database.loadCryptoStates()};

            const auto result = reader.accounts();

            emit accountsReady(result);
        }
        );
}

void LedgerService::requestCategories()
{
    executeRequest(
        QStringLiteral("categories"),
        [this](const State& state) {
            LedgerReadService reader{state.ledger};

            const auto result = reader.categories();

            emit categoriesReady(result);
        }
        );
}

void LedgerService::requestOperations(
    qint64 offset,
    qint64 limit,
    const QUuid& version,
    const OperationFilter& filter,
    const QString& baseCurrencyCode)
{
    executeRequest(
        QStringLiteral("operations"),
        [this, offset, limit, version, filter, baseCurrencyCode](const State& state) {
            LedgerReadService reader{state.ledger};

            const bool resetRequired =
                offset > 0 &&
                version != state.historyVersion;

            auto page = reader.operations(
                resetRequired ? 0 : offset,
                limit,
                filter,
                baseCurrencyCode
                );

            page.version = state.historyVersion;
            page.resetRequired = resetRequired;

            emit operationsReady(page);
        }
        );
}

void LedgerService::addIncome(
    const QUuid& accountId,
    const QUuid& categoryId,
    qint64 amountMinor,
    QDate date,
    const QString& description)
{
    executeCommand(
        QStringLiteral("income"),
        [accountId, categoryId, amountMinor, date, description](
            State& state)
        {
            OperationService service{
                state.database,
                state.ledger
            };

            return service.income(
                accountId,
                categoryId,
                amountMinor,
                date,
                description
                );
        }
        );
}

void LedgerService::addExpense(
    const QUuid& accountId,
    const QUuid& categoryId,
    qint64 amountMinor,
    QDate date,
    const QString& description)
{
    executeCommand(
        QStringLiteral("expense"),
        [accountId, categoryId, amountMinor, date, description](
            State& state)
        {
            OperationService service{
                state.database,
                state.ledger
            };

            return service.expense(
                accountId,
                categoryId,
                amountMinor,
                date,
                description
                );
        }
        );
}

void LedgerService::transfer(
    const QUuid& fromAccountId,
    const QUuid& toAccountId,
    qint64 sentAmountMinor,
    QDate date,
    const QString& description)
{
    executeCommand(
        QStringLiteral("transfer"),
        [fromAccountId, toAccountId, sentAmountMinor, date, description](
            State& state)
        {
            OperationService service{
                state.database,
                state.ledger
            };

            return service.transfer(
                fromAccountId,
                toAccountId,
                sentAmountMinor,
                date,
                description
                );
        }
        );
}

void LedgerService::removeAccount(const QUuid& id)
{
    executeCommand(
        QStringLiteral("removeAccount"),
        [this, id](State& state) {
            ArchiveService service{
                state.database,
                state.ledger
            };

            const auto result = service.removeAccount(id);

            emit removalCompleted(
                QStringLiteral("account"),
                id,
                result == ArchiveService::Result::Archived
                );

            return id;
        }
        );
}

void LedgerService::removeCategory(const QUuid& id)
{
    executeCommand(
        QStringLiteral("removeCategory"),
        [this, id](State& state) {
            ArchiveService service{
                state.database,
                state.ledger
            };

            const auto result = service.removeCategory(id);

            emit removalCompleted(
                QStringLiteral("category"),
                id,
                result == ArchiveService::Result::Archived
                );

            return id;
        }
        );
}

void LedgerService::removeOperation(const QUuid& id)
{
    executeCommand(
        QStringLiteral("removeOperation"),
        [id](State& state) {
            OperationService service{
                state.database,
                state.ledger
            };

            return service.remove(id);
        }
        );
}

void LedgerService::executeRequest(
    const QString& requestName,
    std::function<void(const State&)> action)
{
    QMetaObject::invokeMethod(
        worker_,
        [this, requestName, action = std::move(action)] {
            try {
                if (!state_) {
                    throw std::logic_error(
                        "Database is not open"
                        );
                }

                action(*state_);
            } catch (const std::exception& error) {
                emit requestFailed(
                    requestName,
                    QString::fromUtf8(error.what())
                    );
            }
        },
        Qt::QueuedConnection
        );
}

void LedgerService::executeCommand(
    const QString& commandName,
    std::function<QUuid(State&)> action)
{
    QMetaObject::invokeMethod(
        worker_,
        [this, commandName, action = std::move(action)] {
            try {
                if (!state_) {
                    throw std::logic_error(
                        "Database is not open"
                        );
                }

                const QUuid nextVersion =
                    QUuid::createUuid();

                auto backup = state_->ledger;
                state_->database.beginTransaction();
                QUuid id;
                try {
                    state_->synchronize(SavingsService::today());
                    id = action(*state_);
                    state_->synchronize(SavingsService::today());
                    state_->database.commitTransaction();
                } catch (...) {
                    state_->database.rollbackTransaction();
                    state_->ledger.swap(backup);
                    throw;
                }

                state_->historyVersion = nextVersion;

                emit commandSucceeded(commandName, id);
                emit changed();
            } catch (const std::exception& error) {
                emit commandFailed(
                    commandName,
                    QString::fromUtf8(error.what())
                    );
            }
        },
        Qt::QueuedConnection
        );
}

void LedgerService::executeBybit(
    const QUuid& accountId,
    std::function<void(BybitService&)> action)
{
    QMetaObject::invokeMethod(
        worker_,
        [this, accountId, action = std::move(action)] {
            try {
                if (!state_) {
                    throw std::logic_error(
                        "База данных ещё не открыта"
                        );
                }

                BybitService service{
                    state_->database,
                    state_->ledger
                };

                action(service);
            } catch (const std::exception& error) {
                emit bybitFailed(
                    accountId,
                    QString::fromUtf8(error.what())
                    );
            }
        },
        Qt::QueuedConnection
        );
}

} // namespace services
