#include "BybitInterface.h"

#include "BybitSyncService.h"
#include "LedgerService.h"

#include <exception>

namespace interfaces {

BybitInterface::BybitInterface(
    services::LedgerService& ledger,
    services::BybitSyncService& sync,
    services::BybitCredentialsStore& credentials,
    QObject* parent)
    : QObject(parent),
    ledger_(ledger),
    sync_(sync),
    credentials_(credentials)
{
    connect(
        &sync_,
        &services::BybitSyncService::statesReady,
        this,
        [this](const core::model::CryptoAccountStates& states) {
            accounts_.clear();

            for (auto it = states.cbegin(); it != states.cend(); ++it) {
                accounts_.insert(it.key());
            }

            if (!ready_) {
                ready_ = true;
                emit readyChanged();
            }
        }
        );

    connect(
        &ledger_,
        &services::LedgerService::accountsReady,
        this,
        [this](const services::AccountList& accounts) {
            accounts_.clear();

            for (const auto& account : accounts) {
                if (account.type == core::model::AccountType::Bybit) {
                    accounts_.insert(account.id);
                }
            }
        }
        );

    connect(
        &ledger_,
        &services::LedgerService::commandSucceeded,
        this,
        [this](const QString& command, const QUuid& accountId) {
            if (command != pendingCommand_ || pendingCommand_.isEmpty()) {
                return;
            }

            const auto credentials = pendingCredentials_;
            pendingCredentials_ = {};
            pendingCommand_.clear();

            QString storageError;

            const bool created = command == QStringLiteral("createBybitAccount");
            if (created) accounts_.insert(accountId);

            if (created || !credentials.apiKey.isEmpty()) {
                try {
                    credentials_.save(accountId, credentials);

                    sync_.refresh(
                        accountId,
                        credentials.apiKey,
                        credentials.apiSecret
                        );
                } catch (const std::exception& error) {
                    storageError = (created
                        ? QStringLiteral("Счёт создан, но ключи не сохранены: %1")
                        : QStringLiteral("Название сохранено, но ключи не сохранены: %1"))
                        .arg(QString::fromUtf8(error.what()));
                }
            }

            emit busyChanged();

            if (!created && !storageError.isEmpty()) {
                emit errorOccurred(storageError);
                return;
            }

            emit commandFinished(
                command,
                accountId.toString(QUuid::WithoutBraces)
                );

            if (!storageError.isEmpty()) {
                emit errorOccurred(storageError);
            }
        }
        );

    connect(
        &ledger_,
        &services::LedgerService::commandFailed,
        this,
        [this](const QString& command, const QString& message) {
            if (command != pendingCommand_ || pendingCommand_.isEmpty()) {
                return;
            }

            pendingCommand_.clear();
            pendingCredentials_ = {};

            emit busyChanged();
            emit errorOccurred(message);
        }
        );

    connect(
        &sync_,
        &services::BybitSyncService::failed,
        this,
        [this](const QUuid&, const QString& message) {
            emit errorOccurred(message);
        }
        );
}

bool BybitInterface::reportError(const QString& message)
{
    emit errorOccurred(message);
    return false;
}

bool BybitInterface::begin(const QString& command)
{
    if (!ready_) {
        return reportError(QStringLiteral("База данных ещё не загружена"));
    }

    if (isBusy()) {
        return reportError(QStringLiteral("Дождитесь завершения команды"));
    }

    pendingCommand_ = command;
    emit busyChanged();
    return true;
}

bool BybitInterface::checkAccount(const QUuid& accountId)
{
    if (!ready_) {
        return reportError(QStringLiteral("База данных ещё не загружена"));
    }

    if (accountId.isNull() || !accounts_.contains(accountId)) {
        return reportError(QStringLiteral("Счёт Bybit недоступен"));
    }

    return true;
}

bool BybitInterface::createAccount(
    const QString& name,
    const QString& apiKey,
    const QString& apiSecret)
{
    if (name.trimmed().isEmpty()
        || apiKey.trimmed().isEmpty()
        || apiSecret.trimmed().isEmpty()) {
        return reportError(
            QStringLiteral("Укажите название, ключ и секрет")
            );
    }

    if (!begin(QStringLiteral("createBybitAccount"))) {
        return false;
    }

    pendingCredentials_ = {
        apiKey.trimmed(),
        apiSecret.trimmed()
    };

    ledger_.createBybitAccount(name.trimmed());
    return true;
}

bool BybitInterface::renameAccount(
    const QString& accountId,
    const QString& name)
{
    return updateAccount(accountId, name, {}, {});
}

bool BybitInterface::updateAccount(
    const QString& accountId,
    const QString& name,
    const QString& apiKey,
    const QString& apiSecret)
{
    const QUuid id{accountId};

    if (!checkAccount(id)) {
        return false;
    }

    if (name.trimmed().isEmpty()) {
        return reportError(QStringLiteral("Укажите название счёта"));
    }

    const services::BybitCredentials credentials{apiKey.trimmed(), apiSecret.trimmed()};
    if (credentials.apiKey.isEmpty() != credentials.apiSecret.isEmpty()) {
        return reportError(QStringLiteral("Для замены ключей заполните ключ и секрет"));
    }
    if (!credentials.apiKey.isEmpty() && sync_.isUpdating(id)) {
        return reportError(QStringLiteral("Дождитесь завершения обновления Bybit"));
    }
    if (!begin(QStringLiteral("renameBybitAccount"))) {
        return false;
    }

    pendingCredentials_ = credentials;
    ledger_.renameBybitAccount(id, name.trimmed());
    return true;
}

bool BybitInterface::setCredentials(
    const QString& accountId,
    const QString& apiKey,
    const QString& apiSecret)
{
    const QUuid id{accountId};

    if (!checkAccount(id)) {
        return false;
    }

    if (sync_.isUpdating(id)) {
        return reportError(
            QStringLiteral("Дождитесь завершения обновления Bybit")
            );
    }

    try {
        const services::BybitCredentials credentials{
            apiKey.trimmed(),
            apiSecret.trimmed()
        };

        credentials_.save(id, credentials);

        return sync_.refresh(
            id,
            credentials.apiKey,
            credentials.apiSecret
            );
    } catch (const std::exception& error) {
        return reportError(QString::fromUtf8(error.what()));
    }
}

bool BybitInterface::refreshAccount(const QString& accountId)
{
    const QUuid id{accountId};

    if (!checkAccount(id)) {
        return false;
    }

    try {
        const auto credentials = credentials_.load();
        const auto found = credentials.constFind(id);

        if (found == credentials.cend()) {
            return reportError(
                QStringLiteral("Для счёта Bybit не сохранены ключи")
                );
        }

        return sync_.refresh(
            id,
            found->apiKey,
            found->apiSecret
            );
    } catch (const std::exception& error) {
        return reportError(QString::fromUtf8(error.what()));
    }
}

} // namespace interfaces