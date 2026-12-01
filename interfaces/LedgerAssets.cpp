#include "LedgerInterface.h"
#include "LedgerPresentation.h"
#include "SavingsService.h"

namespace interfaces {

QStringList LedgerInterface::accountRoles()
{
    return {"id", "name", "type", "typeText", "currencyCode", "openingInput", "limitInput", "isCreditCard",
        "primaryLabel", "primaryText", "balanceText", "creditLimitText", "debtText", "includeDebtInTotal",
        "depositPayout", "depositFirstDate", "depositMaturityDate", "depositReplenishable", "depositWithdrawable",
        "depositCapitalized", "depositRecipientId", "assetClass", "annualRateInput", "savingsPayout", "savingsBasis", "savingsStartDate", "savingsPaymentDay"};
}

void LedgerInterface::rebuildAccountViews()
{
    QVariantList rows;
    for (int i = 0; i < accounts_.count(); ++i) {
        const auto row = accounts_.row(i);
        if (row.value(QStringLiteral("assetClass")).toInt() == selectedAsset_) rows.push_back(row);
    }
    visibleAccounts_.setRows(rows);
}

void LedgerInterface::setSelectedAsset(int asset)
{
    if (asset < 0 || asset > 2 || selectedAsset_ == asset) return;
    selectedAsset_ = asset;
    rebuildAccountViews();
    emit selectedAssetChanged();
    emit accountsChanged();
    emit availabilityChanged();
    emit assetBalancesChanged();
    filterHistory({}, {});
}

QString LedgerInterface::selectedAssetName() const
{
    switch (selectedAsset_) {
    case 1: return QStringLiteral("Криптовалюта");
    case 2: return QStringLiteral("Инвестиции");
    default: return QStringLiteral("Фиат");
    }
}

QString LedgerInterface::selectedAccountsCaption() const { return presentation::accountsCaption(visibleAccounts_.count()); }

QString LedgerInterface::fiatAccountsCaption() const
{
    int count = 0;
    for (int i = 0; i < accounts_.count(); ++i)
        if (accounts_.row(i).value(QStringLiteral("assetClass")).toInt() == 0) ++count;
    return presentation::accountsCaption(count);
}

QString LedgerInterface::cryptoAccountsCaption() const
{
    int count = 0;
    for (int i = 0; i < accounts_.count(); ++i)
        if (accounts_.row(i).value(QStringLiteral("assetClass")).toInt() == 1) ++count;
    return presentation::accountsCaption(count);
}

QString LedgerInterface::investmentAccountsCaption() const
{
    int count = 0;
    for (int i = 0; i < accounts_.count(); ++i)
        if (accounts_.row(i).value(QStringLiteral("assetClass")).toInt() == 2) ++count;
    return presentation::accountsCaption(count);
}

QString LedgerInterface::suggestedAccountId() const
{
    if (!historyAccountId().isEmpty()) return historyAccountId();
    return visibleAccounts_.count() > 0 ? visibleAccounts_.row(0).value(QStringLiteral("id")).toString() : QString{};
}

QVariantMap LedgerInterface::accountDetails(const QString& id) const
{
    for (int i = 0; i < accounts_.count(); ++i) {
        const auto row = accounts_.row(i);
        if (row.value(QStringLiteral("id")).toString() == id) return row;
    }
    return {};
}

QString LedgerInterface::savingsTodayText() const
{
    return services::SavingsService::today().toString(presentation::operationDateFormat);
}

int LedgerInterface::savingsPaymentDay() const { return services::SavingsService::today().day(); }

} // namespace interfaces
