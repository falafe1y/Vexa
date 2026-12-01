#pragma once

#include "EconomicIndicatorsService.h"

namespace interfaces {

class EconomicIndicatorsInterface final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString keyRateText READ keyRateText NOTIFY changed)
    Q_PROPERTY(QString keyRateCaption READ keyRateCaption NOTIFY changed)
    Q_PROPERTY(QString inflationText READ inflationText NOTIFY changed)
    Q_PROPERTY(QString inflationCaption READ inflationCaption NOTIFY changed)
public:
    explicit EconomicIndicatorsInterface(services::EconomicIndicatorsService& service, QObject* parent = nullptr);
    QString keyRateText() const;
    QString keyRateCaption() const;
    QString inflationText() const;
    QString inflationCaption() const;
signals:
    void changed();
private:
    services::EconomicIndicatorsService& service_;
};

} // namespace interfaces
