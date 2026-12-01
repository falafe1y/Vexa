#pragma once

#include "BybitClient.h"
#include "CryptoAccountState.h"

#include <QHash>
#include <QObject>
#include <QString>
#include <QUuid>

namespace services {

class LedgerService;

class BybitCredentialsStore;

class BybitSyncService final : public QObject
{
    Q_OBJECT

public:
    explicit BybitSyncService(
        LedgerService& ledger,
        BybitCredentialsStore& credentials,
        QObject* parent = nullptr
        );

    // true — попытка обновления поставлена в очередь.
    bool refresh(
        const QUuid& accountId,
        const QString& apiKey,
        const QString& apiSecret
        );

    [[nodiscard]] bool isUpdating(const QUuid& accountId) const;

signals:
    void statesReady(
        const core::model::CryptoAccountStates& states
        );

    void balanceUpdated(
        const QUuid& accountId,
        const QString& balanceUsd,
        qint64 updatedAtMs
        );

    void updatingChanged(const QUuid& accountId, bool updating);
    void updateSkipped(const QUuid& accountId);
    void failed(const QUuid& accountId, const QString& message);

private:
    enum class Stage
    {
        Waiting,
        Requesting,
        Saving
    };

    struct Pending
    {
        QString apiKey;
        QString apiSecret;
        Stage stage = Stage::Waiting;
    };

    bool finish(const QUuid& accountId);
    void fail(const QUuid& accountId, const QString& message);

    LedgerService& ledger_;
    BybitCredentialsStore& credentials_;
    api::BybitClient client_;
    QHash<QUuid, Pending> pending_;
    bool startupHandled_ = false;
};

} // namespace services