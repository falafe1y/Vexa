#include "Database.h"

#include <QRegularExpression>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

#include <stdexcept>

namespace core::db {
namespace {

void prepare(QSqlQuery& query, const QString& sql)
{
    if (!query.prepare(sql)) {
        throw std::runtime_error(
            query.lastError().text().toStdString()
        );
    }
}

void run(QSqlQuery& query)
{
    if (!query.exec()) {
        throw std::runtime_error(
            query.lastError().text().toStdString()
        );
    }
}

} // namespace

void Database::migrateCrypto()
{
    QSqlQuery query{QSqlDatabase::database()};

    prepare(query, QStringLiteral(R"(
        CREATE TABLE IF NOT EXISTS crypto_accounts (
            account_id TEXT PRIMARY KEY NOT NULL
                REFERENCES accounts(id) ON DELETE CASCADE,

            balance_usd TEXT,

            last_attempt_ms INTEGER NOT NULL
                CHECK (
                    typeof(last_attempt_ms) = 'integer'
                    AND last_attempt_ms >= 0
                ),

            updated_at_ms INTEGER
                CHECK (
                    updated_at_ms IS NULL
                    OR (
                        typeof(updated_at_ms) = 'integer'
                        AND updated_at_ms >= 0
                    )
                ),

            CHECK (
                (balance_usd IS NULL AND updated_at_ms IS NULL)
                OR
                (balance_usd IS NOT NULL AND updated_at_ms IS NOT NULL)
            )
        )
    )"));

    run(query);
}

bool Database::claimCryptoUpdate(
    const QUuid& accountId,
    qint64 nowMs,
    qint64 minimumIntervalMs)
{
    if (accountId.isNull() || nowMs < 0 || minimumIntervalMs <= 0) {
        throw std::invalid_argument(
            "Некорректные параметры обновления криптосчёта"
        );
    }

    QSqlQuery query{QSqlDatabase::database()};

    prepare(query, QStringLiteral(R"(
        INSERT INTO crypto_accounts (
            account_id,
            last_attempt_ms
        )
        SELECT id, :now
        FROM accounts
        WHERE id = :id
          AND type = :type
          AND archived = 0

        ON CONFLICT(account_id) DO UPDATE SET
            last_attempt_ms = excluded.last_attempt_ms

        WHERE crypto_accounts.last_attempt_ms <= :cutoff
    )"));

    query.bindValue(
        QStringLiteral(":id"),
        accountId.toString(QUuid::WithoutBraces)
    );

    query.bindValue(
        QStringLiteral(":type"),
        static_cast<int>(core::model::AccountType::Bybit)
    );

    query.bindValue(
        QStringLiteral(":now"),
        nowMs
    );

    query.bindValue(
        QStringLiteral(":cutoff"),
        nowMs - minimumIntervalMs
    );

    run(query);

    return query.numRowsAffected() == 1;
}

void Database::saveCryptoBalance(
    const QUuid& accountId,
    const QString& balanceUsd,
    qint64 updatedAtMs)
{
    static const QRegularExpression decimal(
        QStringLiteral(R"(\A-?[0-9]+(?:\.[0-9]+)?\z)")
    );

    if (accountId.isNull() || updatedAtMs < 0 || !decimal.match(balanceUsd).hasMatch()) {
        throw std::invalid_argument(
            "Некорректный баланс криптосчёта"
        );
    }

    QSqlQuery query{QSqlDatabase::database()};

    prepare(query, QStringLiteral(R"(
        UPDATE crypto_accounts
        SET balance_usd = :balance,
            updated_at_ms = :updated
        WHERE account_id = :id
    )"));

    query.bindValue(
        QStringLiteral(":id"),
        accountId.toString(QUuid::WithoutBraces)
    );

    query.bindValue(
        QStringLiteral(":balance"),
        balanceUsd
    );

    query.bindValue(
        QStringLiteral(":updated"),
        updatedAtMs
    );

    run(query);

    if (query.numRowsAffected() != 1) {
        throw std::runtime_error(
            "Не найдена запись обновления криптосчёта"
        );
    }
}

QHash<QUuid, core::model::CryptoAccountState> Database::loadCryptoStates() const
{
    QSqlQuery query{QSqlDatabase::database()};

    prepare(query, QStringLiteral(R"(
        SELECT account_id,
               balance_usd,
               last_attempt_ms,
               updated_at_ms
        FROM crypto_accounts
    )"));

    run(query);

    QHash<QUuid, core::model::CryptoAccountState> states;

    while (query.next()) {
        core::model::CryptoAccountState state;

        state.accountId = QUuid{query.value(0).toString()};
        state.balanceUsd = query.value(1).toString();
        state.lastAttemptMs = query.value(2).toLongLong();
        state.updatedAtMs = query.value(3).isNull()
                                ? 0
                                : query.value(3).toLongLong();

        states.insert(state.accountId, state);
    }

    if (query.lastError().isValid()) {
        throw std::runtime_error(
            query.lastError().text().toStdString()
        );
    }

    return states;
}

} // namespace core::db