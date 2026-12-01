#pragma once

#include <QHash>
#include <QMetaType>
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

using CryptoAccountStates = QHash<QUuid, CryptoAccountState>;

} // namespace core::model

Q_DECLARE_METATYPE(core::model::CryptoAccountState)
Q_DECLARE_METATYPE(core::model::CryptoAccountStates)