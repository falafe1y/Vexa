#pragma once

#include <QJsonObject>
#include <QSet>
#include <QTimer>

namespace interfaces { class LedgerInterface; class UpdateInterface; class EconomicIndicatorsInterface; class BybitInterface; }

namespace mobile {
// Адаптер представления. Команды передаются соответствующим интерфейсам.
class AndroidUi final : public QObject
{
    Q_OBJECT
public:
    AndroidUi(interfaces::LedgerInterface&, interfaces::UpdateInterface&,
              interfaces::EconomicIndicatorsInterface&, interfaces::BybitInterface&,
              QObject* parent = nullptr);
    ~AndroidUi() override;
    void start();
    void dispatch(const QJsonObject& command);
    QJsonObject snapshot();
signals:
    void messageReady(const QJsonObject& message);
private slots:
    void invalidate();
private:
    void flush();
    void watch(QObject& object);
    void reply(bool success, const QString& error = {});
    interfaces::LedgerInterface& ledger_;
    interfaces::UpdateInterface& updates_;
    interfaces::EconomicIndicatorsInterface& economic_;
    interfaces::BybitInterface& bybit_;
    QTimer timer_;
    QSet<QString> dirtyModels_;
    QJsonObject cache_;
    QJsonObject sent_;
    qint64 request_ = 0;
    bool bybitCommand_ = false;
    qint64 historyRevision_ = 0;
};
}
