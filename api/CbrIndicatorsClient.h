#pragma once

#include "EconomicIndicator.h"

#include <QNetworkAccessManager>

namespace api {

class CbrIndicatorsClient final : public QObject
{
    Q_OBJECT
public:
    enum class Kind { KeyRate, Inflation };

    explicit CbrIndicatorsClient(QObject* parent = nullptr);
    void request(QDate today);
    [[nodiscard]] static core::model::EconomicIndicator parse(
        const QByteArray& xml, Kind kind, QDate today);

signals:
    void keyRateReceived(QDate date, int hundredths);
    void inflationReceived(QDate month, int hundredths);
    void failed(const QString& message);

private:
    void fetch(Kind kind, QDate today);
    QNetworkAccessManager network_;
    bool keyRatePending_ = false;
    bool inflationPending_ = false;
};

} // namespace api
