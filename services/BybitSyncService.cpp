#include "BybitSyncService.h"

#include "LedgerService.h"

namespace services {

BybitSyncService::BybitSyncService(
    LedgerService& ledger,
    QObject* parent)
    : QObject(parent),
    ledger_(ledger),
    client_(this)
{
    // После открытия БД загружаем сохранённые состояния.
    connect(
        &ledger_,
        &LedgerService::loaded,
        this,
        [this] {
            ledger_.requestBybitStates();
        }
        );

    connect(
        &ledger_,
        &LedgerService::bybitStatesReady,
        this,
        &BybitSyncService::statesReady
        );

    connect(
        &ledger_,
        &LedgerService::bybitUpdateClaimed,
        this,
        [this](const QUuid& accountId, bool allowed) {
            auto it = pending_.find(accountId);

            if (it == pending_.end()
                || it->stage != Stage::Waiting) {
                return;
            }

            if (!allowed) {
                finish(accountId);
                emit updateSkipped(accountId);
                return;
            }

            const QString key = it->apiKey;
            const QString secret = it->apiSecret;

            it->apiKey.clear();
            it->apiSecret.clear();
            it->stage = Stage::Requesting;

            const bool started = client_.requestBalance(
                accountId,
                key,
                secret
                );

            // Клиент также может сообщить ошибку прямо во время вызова.
            if (!started && pending_.contains(accountId)) {
                fail(
                    accountId,
                    QStringLiteral("Не удалось запустить запрос Bybit")
                    );
            }
        }
        );

    connect(
        &client_,
        &api::BybitClient::balanceReceived,
        this,
        [this](const QUuid& accountId, const QString& balanceUsd) {
            auto it = pending_.find(accountId);

            if (it == pending_.end()
                || it->stage != Stage::Requesting) {
                return;
            }

            it->stage = Stage::Saving;
            ledger_.storeBybitBalance(accountId, balanceUsd);
        }
        );

    connect(
        &ledger_,
        &LedgerService::bybitBalanceStored,
        this,
        [this](
            const QUuid& accountId,
            const QString& balanceUsd,
            qint64 updatedAtMs)
        {
            const auto it = pending_.constFind(accountId);

            if (it == pending_.cend()
                || it->stage != Stage::Saving) {
                return;
            }

            finish(accountId);

            emit balanceUpdated(
                accountId,
                balanceUsd,
                updatedAtMs
                );
        }
        );

    connect(
        &client_,
        &api::BybitClient::failed,
        this,
        [this](const QUuid& accountId, const QString& message) {
            fail(accountId, message);
        }
        );

    connect(
        &ledger_,
        &LedgerService::bybitFailed,
        this,
        [this](const QUuid& accountId, const QString& message) {
            if (accountId.isNull()) {
                // Ошибка загрузки общего списка состояний.
                emit failed(accountId, message);
                return;
            }

            fail(accountId, message);
        }
        );
}

bool BybitSyncService::refresh(
    const QUuid& accountId,
    const QString& apiKey,
    const QString& apiSecret)
{
    if (pending_.contains(accountId)) {
        return false;
    }

    const QString key = apiKey.trimmed();
    const QString secret = apiSecret.trimmed();

    if (accountId.isNull() || key.isEmpty() || secret.isEmpty()) {
        emit failed(
            accountId,
            QStringLiteral("Не указан счёт, ключ или секрет Bybit")
            );
        return false;
    }

    pending_.insert(accountId, Pending{key, secret});

    emit updatingChanged(accountId, true);

    ledger_.claimBybitUpdate(accountId);
    return true;
}

bool BybitSyncService::isUpdating(const QUuid& accountId) const
{
    return pending_.contains(accountId);
}

bool BybitSyncService::finish(const QUuid& accountId)
{
    if (pending_.remove(accountId) == 0) {
        return false;
    }

    emit updatingChanged(accountId, false);
    return true;
}

void BybitSyncService::fail(
    const QUuid& accountId,
    const QString& message)
{
    if (finish(accountId)) {
        emit failed(accountId, message);
    }
}

} // namespace services