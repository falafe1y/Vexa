#pragma once

#include "CryptoAccountState.h"

#include <QHash>
#include <QString>
#include <QUuid>
#include <QtTypes>

namespace core::db {
class Database;
}

namespace core::model {
class Ledger;
}

namespace services {

class BybitService final
{
public:
    BybitService(
        core::db::Database& database,
        core::model::Ledger& ledger)
        : database_(database),
        ledger_(ledger)
    {
    }

    [[nodiscard]] QUuid create(const QString& name);

    [[nodiscard]] QUuid rename(
        const QUuid& accountId,
        const QString& name
        );

    [[nodiscard]]
    QHash<QUuid, core::model::CryptoAccountState> loadStates() const;

    // Проверяет интервал и сохраняет время попытки.
    [[nodiscard]] bool claimUpdate(
        const QUuid& accountId,
        qint64 nowMs
        );

    void saveBalance(
        const QUuid& accountId,
        const QString& balanceUsd,
        qint64 updatedAtMs
        );

private:
    void requireActiveAccount(const QUuid& accountId) const;

    core::db::Database& database_;
    core::model::Ledger& ledger_;
};

} // namespace services