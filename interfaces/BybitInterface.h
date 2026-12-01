#pragma once

#include "BybitCredentialsStore.h"

#include <QObject>
#include <QSet>
#include <QString>
#include <QUuid>

namespace services {
class LedgerService;
class BybitSyncService;
}

namespace interfaces {

class BybitInterface final : public QObject
{
    Q_OBJECT

    Q_PROPERTY(bool ready READ isReady NOTIFY readyChanged)
    Q_PROPERTY(bool busy READ isBusy NOTIFY busyChanged)

public:
    BybitInterface(
        services::LedgerService& ledger,
        services::BybitSyncService& sync,
        services::BybitCredentialsStore& credentials,
        QObject* parent = nullptr
        );

    bool isReady() const noexcept { return ready_; }
    bool isBusy() const noexcept { return !pendingCommand_.isEmpty(); }

    Q_INVOKABLE bool createAccount(
        const QString& name,
        const QString& apiKey,
        const QString& apiSecret
        );

    Q_INVOKABLE bool renameAccount(
        const QString& accountId,
        const QString& name
        );

    // Пустая пара ключей сохраняет текущие данные подключения.
    Q_INVOKABLE bool updateAccount(
        const QString& accountId,
        const QString& name,
        const QString& apiKey,
        const QString& apiSecret
        );

    Q_INVOKABLE bool setCredentials(
        const QString& accountId,
        const QString& apiKey,
        const QString& apiSecret
        );

    Q_INVOKABLE bool refreshAccount(const QString& accountId);

signals:
    void readyChanged();
    void busyChanged();

    void commandFinished(
        const QString& command,
        const QString& accountId
        );

    void errorOccurred(const QString& message);

private:
    bool begin(const QString& command);
    bool checkAccount(const QUuid& accountId);
    bool reportError(const QString& message);

    services::LedgerService& ledger_;
    services::BybitSyncService& sync_;
    services::BybitCredentialsStore& credentials_;

    QSet<QUuid> accounts_;
    services::BybitCredentials pendingCredentials_;
    QString pendingCommand_;
    bool ready_ = false;
};

} // namespace interfaces