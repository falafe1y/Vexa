#pragma once

#include "ExchangeRates.h"

#include <QNetworkAccessManager>
#include <QObject>

namespace api {

class CbrCurrencyClient final : public QObject
{
    Q_OBJECT
public:
    explicit CbrCurrencyClient(QObject* parent = nullptr);
    void request(QDate date = {});
    [[nodiscard]] static core::model::ExchangeRates parse(const QByteArray& xml);

signals:
    void received(const core::model::ExchangeRates& rates);
    void failed(const QString& message);

private:
    QNetworkAccessManager network_;
    bool pending_ = false;
};

} // namespace api
