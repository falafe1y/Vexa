#include "EconomicIndicatorsInterface.h"

#include <QLocale>

namespace interfaces {
namespace {
QString percentage(core::model::EconomicIndicator value)
{
    if (!value.isValid()) return QStringLiteral("Нет данных");
    const QLocale ru(QLocale::Russian, QLocale::Russia);
    return ru.toString(value.hundredths / 100.0, 'f', 2) + QStringLiteral(" %");
}
} // namespace

EconomicIndicatorsInterface::EconomicIndicatorsInterface(services::EconomicIndicatorsService& service, QObject* parent)
    : QObject(parent), service_(service)
{
    connect(&service_, &services::EconomicIndicatorsService::changed,
            this, &EconomicIndicatorsInterface::changed);
}

QString EconomicIndicatorsInterface::keyRateText() const { return percentage(service_.keyRate()); }
QString EconomicIndicatorsInterface::inflationText() const { return percentage(service_.inflation()); }

QString EconomicIndicatorsInterface::keyRateCaption() const
{
    const auto value = service_.keyRate();
    if (!value.isValid()) return QStringLiteral("Банк России · данные ещё не получены");
    const QLocale ru(QLocale::Russian, QLocale::Russia);
    return QStringLiteral("За %1").arg(ru.toString(value.date, QStringLiteral("dd.MM.yyyy")));
}

QString EconomicIndicatorsInterface::inflationCaption() const
{
    const auto value = service_.inflation();
    if (!value.isValid()) return QStringLiteral("Росстат / Банк России · данные ещё не получены");
    const QLocale ru(QLocale::Russian, QLocale::Russia);
    return QStringLiteral("За %1 %2")
        .arg(ru.standaloneMonthName(value.date.month(), QLocale::LongFormat))
        .arg(value.date.year());
}

} // namespace interfaces
