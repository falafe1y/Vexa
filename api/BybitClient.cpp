#include "BybitClient.h"

#include <QDebug>
#include <QCryptographicHash>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QMessageAuthenticationCode>
#include <QNetworkReply>
#include <QRegularExpression>
#include <QTimer>
#include <QUrl>

#include <stdexcept>
#include <utility>

namespace api {
namespace {

constexpr qint64 responseLimit = 1024 * 1024;
constexpr int timeoutMs = 10000;

QJsonObject parseResponse(QNetworkReply* reply)
{
    if (reply->error() != QNetworkReply::NoError) {
        throw std::runtime_error(
            QStringLiteral("Ошибка запроса Bybit: %1")
                .arg(reply->errorString())
                .toStdString()
        );
    }

    const int status = reply->attribute(
                                QNetworkRequest::HttpStatusCodeAttribute
                                ).toInt();

    if (status != 200) {
        throw std::runtime_error(
            QStringLiteral("Bybit API HTTP %1")
                .arg(status)
                .toStdString()
        );
    }
    else {
        qDebug() << "Bybit API status 200";
    }

    const QByteArray data = reply->readAll();

    if (data.size() > responseLimit) {
        throw std::runtime_error("Ответ Bybit слишком большой");
    }

    QJsonParseError error;
    const auto document = QJsonDocument::fromJson(data, &error);

    if (error.error != QJsonParseError::NoError || !document.isObject()) {
        throw std::runtime_error("Некорректный ответ Bybit");
    }

    const auto root = document.object();
    const auto code = root.value(QStringLiteral("retCode"));

    if (!code.isDouble()) {
        throw std::runtime_error(
            "В ответе Bybit отсутствует код результата"
        );
    }

    if (code.toDouble() != 0) {
        throw std::runtime_error(
            QStringLiteral("Ошибка Bybit %1: %2")
                .arg(code.toInt())
                .arg(root.value(QStringLiteral("retMsg")).toString())
                .toStdString()
        );
    }

    return root;
}

} // namespace

BybitClient::BybitClient(QObject* parent)
    : QObject(parent),
    network_(this)
{
}

void BybitClient::get(
    const QUuid& accountId,
    QNetworkRequest request,
    Handler handler)
{
    request.setTransferTimeout(timeoutMs);
    request.setAttribute(
        QNetworkRequest::RedirectPolicyAttribute,
        QNetworkRequest::ManualRedirectPolicy
    );
    request.setRawHeader("Accept", "application/json");
    request.setRawHeader("User-Agent", "Vexa");

    auto* reply = network_.get(request);

    QTimer::singleShot(timeoutMs, reply, [reply] {
        if (!reply->isFinished()) {
            reply->abort();
        }
    });

    connect(reply, &QNetworkReply::readyRead, this, [reply] {
        if (reply->bytesAvailable() > responseLimit) {
            reply->abort();
        }
    });

    connect(
        reply,
        &QNetworkReply::finished,
        this,
        [this, reply, accountId, handler = std::move(handler)] {
            reply->deleteLater();

            try {
                const auto root = parseResponse(reply);
                handler(root);
            } catch (const std::exception& error) {
                pending_.remove(accountId);
                emit failed(
                    accountId,
                    QString::fromUtf8(error.what())
                );
            }
        }
    );
}

bool BybitClient::requestBalance(
    const QUuid& accountId,
    const QString& apiKey,
    const QString& apiSecret)
{
    if (pending_.contains(accountId)) {
        return false;
    }

    const QByteArray key = apiKey.trimmed().toUtf8();
    const QByteArray secret = apiSecret.trimmed().toUtf8();

    if (accountId.isNull() || key.isEmpty() || secret.isEmpty()) {
        emit failed(
            accountId,
            QStringLiteral("Не указан счёт, ключ или секрет Bybit")
        );
        return false;
    }

    pending_.insert(accountId);

    QNetworkRequest timeRequest{
        QUrl(QStringLiteral(
            "https://api.bybit.com/v5/market/time"
        ))
    };

    get(
        accountId,
        timeRequest,
        [this, accountId, key, secret](const QJsonObject& root) {
            // Поле time содержит время Bybit в миллисекундах.
            const qint64 serverTime = root.value(QStringLiteral("time")).toInteger(-1);

            if (serverTime <= 0) {
                throw std::runtime_error(
                    "Bybit не вернул корректное серверное время"
                );
            }

            const QByteArray timestamp = QByteArray::number(serverTime);
            const QByteArray window = "5000";
            const QByteArray query = "valuationCurrency=USD";

            const QByteArray signature = QMessageAuthenticationCode::hash(
                    timestamp + key + window + query,
                    secret,
                    QCryptographicHash::Sha256
                ).toHex();

            QNetworkRequest balanceRequest{
                QUrl(QStringLiteral(
                    "https://api.bybit.com/v5/asset/asset-overview"
                    "?valuationCurrency=USD"
                ))
            };

            balanceRequest.setRawHeader("X-BAPI-API-KEY", key);
            balanceRequest.setRawHeader("X-BAPI-TIMESTAMP", timestamp);
            balanceRequest.setRawHeader("X-BAPI-RECV-WINDOW", window);
            balanceRequest.setRawHeader("X-BAPI-SIGN", signature);

            get(
                accountId,
                balanceRequest,
                [this, accountId](const QJsonObject& response) {
                    const auto result = response.value(
                                        QStringLiteral("result")).toObject();

                    const QString balance = result.value(
                                        QStringLiteral("totalEquity")).toString();

                    static const QRegularExpression decimal(
                        QStringLiteral(R"(^-?[0-9]+(?:\.[0-9]+)?$)")
                    );

                    if (!decimal.match(balance).hasMatch()) {
                        throw std::runtime_error(
                            "Bybit не вернул корректный общий баланс"
                        );
                    }

                    pending_.remove(accountId);
                    emit balanceReceived(accountId, balance);
                }
                );
        }
        );

    return true;
}

} // namespace api