#pragma once

#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QObject>
#include <QSet>
#include <QString>
#include <QUuid>

#include <functional>

namespace api {

class BybitClient final : public QObject
{
    Q_OBJECT

public:
    explicit BybitClient(QObject* parent = nullptr);

    // false — запрос уже выполняется или параметры некорректны.
    bool requestBalance(
        const QUuid& accountId,
        const QString& apiKey,
        const QString& apiSecret
        );

signals:
    void balanceReceived(
        const QUuid& accountId,
        const QString& balanceUsd
        );

    void failed(
        const QUuid& accountId,
        const QString& message
        );

private:
    using Handler = std::function<void(const QJsonObject&)>;

    void get(
        const QUuid& accountId,
        QNetworkRequest request,
        Handler handler
        );

    QNetworkAccessManager network_;
    QSet<QUuid> pending_;
};

} // namespace api