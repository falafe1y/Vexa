#pragma once

#include <QString>
#include <QUuid>
#include <QtTypes>

namespace core::model {

struct CryptoAccountState
{
    QUuid accountId;

    // Пустая строка — баланс ещё не получен.
    QString balanceUsd;

    // Время UTC в миллисекундах с начала эпохи Unix.
    qint64 lastAttemptMs = 0;
    qint64 updatedAtMs = 0;
};

} // namespace core::model