#pragma once

#include "LedgerService.h"
#include "ReadListModel.h"
#include "SettingsService.h"

#include <QHash>
#include <QObject>
#include <QStringList>
#include <QUuid>

#include <functional>

namespace interfaces {

class LedgerInterface final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool ready READ isReady NOTIFY readyChanged)
    Q_PROPERTY(int selectedAsset READ selectedAsset WRITE setSelectedAsset NOTIFY selectedAssetChanged)
    Q_PROPERTY(QString selectedAssetName READ selectedAssetName NOTIFY selectedAssetChanged)
    Q_PROPERTY(QString fiatBalanceText READ fiatBalanceText NOTIFY assetBalancesChanged)
    Q_PROPERTY(QString cryptoBalanceText READ cryptoBalanceText NOTIFY assetBalancesChanged)
    Q_PROPERTY(QString investmentBalanceText READ investmentBalanceText NOTIFY assetBalancesChanged)
    Q_PROPERTY(QString selectedAssetBalanceText READ selectedAssetBalanceText NOTIFY assetBalancesChanged)
    Q_PROPERTY(QString selectedAccountsCaption READ selectedAccountsCaption NOTIFY accountsChanged)
    Q_PROPERTY(QString fiatAccountsCaption READ fiatAccountsCaption NOTIFY accountsChanged)
    Q_PROPERTY(QString cryptoAccountsCaption READ cryptoAccountsCaption NOTIFY accountsChanged)
    Q_PROPERTY(QString investmentAccountsCaption READ investmentAccountsCaption NOTIFY accountsChanged)
    Q_PROPERTY(QAbstractItemModel* visibleAccountsModel READ visibleAccountsModel CONSTANT)
    Q_PROPERTY(QString totalBalanceText READ totalBalanceText NOTIFY totalBalanceChanged)
    Q_PROPERTY(bool historyLoading READ isHistoryLoading NOTIFY historyStateChanged)
    Q_PROPERTY(bool historyLoadingMore READ isHistoryLoadingMore NOTIFY historyStateChanged)
    Q_PROPERTY(bool historyHasMore READ historyHasMore NOTIFY historyStateChanged)
    Q_PROPERTY(QString historyCaption READ historyCaption NOTIFY historyStateChanged)
    Q_PROPERTY(QString historyAccountId READ historyAccountId WRITE setHistoryAccountId NOTIFY historyFilterChanged)
    Q_PROPERTY(QString historyCategoryId READ historyCategoryId NOTIFY historyFilterChanged)
    Q_PROPERTY(QString historyCategoryName READ historyCategoryName NOTIFY historyCategoryNameChanged)
    Q_PROPERTY(QString historySearchText READ historySearchText WRITE setHistorySearchText NOTIFY historyFilterChanged)
    Q_PROPERTY(int historyOperationType READ historyOperationType WRITE setHistoryOperationType NOTIFY historyFilterChanged)
    Q_PROPERTY(QVariantMap historyDays READ historyDays NOTIFY historyStateChanged)
    Q_PROPERTY(bool commandPending READ isCommandPending NOTIFY commandStateChanged)
    Q_PROPERTY(bool canAddOperation READ canAddOperation NOTIFY availabilityChanged)
    Q_PROPERTY(bool canTransfer READ canTransfer NOTIFY availabilityChanged)
    Q_PROPERTY(QString accountsCaption READ accountsCaption NOTIFY accountsChanged)
    Q_PROPERTY(QString baseCurrencyCode READ baseCurrencyCode NOTIFY baseCurrencyChanged)
    Q_PROPERTY(int baseCurrencyIndex READ baseCurrencyIndex NOTIFY baseCurrencyChanged)
    Q_PROPERTY(QStringList currencyCodes READ currencyCodes CONSTANT)
    Q_PROPERTY(QAbstractItemModel* accountsModel READ accountsModel CONSTANT)
    Q_PROPERTY(QAbstractItemModel* categoriesModel READ categoriesModel CONSTANT)
    Q_PROPERTY(QAbstractItemModel* incomeCategoriesModel READ incomeCategoriesModel CONSTANT)
    Q_PROPERTY(QAbstractItemModel* expenseCategoriesModel READ expenseCategoriesModel CONSTANT)
    Q_PROPERTY(QAbstractItemModel* historyModel READ historyModel CONSTANT)
    Q_PROPERTY(QAbstractItemModel* expenseSummaryModel READ expenseSummaryModel CONSTANT)
    Q_PROPERTY(QString expenseTotalText READ expenseTotalText NOTIFY expenseSummaryChanged)
    Q_PROPERTY(QString expenseSummaryCaption READ expenseSummaryCaption NOTIFY expenseSummaryChanged)

public:
    explicit LedgerInterface(services::LedgerService& service,
                             services::SettingsService& settings,
                             QObject* parent = nullptr);

    bool isReady() const noexcept { return ready_; }
    int selectedAsset() const noexcept { return selectedAsset_; }
    void setSelectedAsset(int asset);
    QString selectedAssetName() const;
    QString fiatBalanceText() const { return fiatBalanceText_; }
    QString cryptoBalanceText() const { return cryptoBalanceText_; }
    QString investmentBalanceText() const { return investmentBalanceText_; }
    QString selectedAssetBalanceText() const
    {
        switch (selectedAsset_) {
        case 1: return cryptoBalanceText_;
        case 2: return investmentBalanceText_;
        default: return fiatBalanceText_;
        }
    }
    QString selectedAccountsCaption() const;
    QString fiatAccountsCaption() const;
    QString cryptoAccountsCaption() const;
    QString investmentAccountsCaption() const;
    QAbstractItemModel* visibleAccountsModel() noexcept { return &visibleAccounts_; }
    Q_INVOKABLE QString suggestedAccountId() const;
    Q_INVOKABLE QVariantMap accountDetails(const QString& id) const;
    Q_INVOKABLE QVariantMap depositDefaults(int payout, int term) const;
    Q_INVOKABLE QVariantList depositRecipients(const QString& currency) const;
    Q_INVOKABLE bool createDepositAccount(const QString& name, const QString& currency, const QString& amount,
        const QString& rate, int payout, bool replenish, bool withdraw, bool capitalize, const QString& recipient,
        const QString& first, int term, const QString& maturity);
    Q_INVOKABLE bool updateDepositAccount(const QString& id, const QString& name, const QString& rate);
    Q_INVOKABLE QString savingsTodayText() const;
    Q_INVOKABLE int savingsPaymentDay() const;
    Q_INVOKABLE bool createSavingsAccount(const QString& name, const QString& currencyCode,
        const QString& amount, const QString& annualRate, int payout, int basis,
        const QString& startDate, int paymentDay);
    Q_INVOKABLE bool updateSavingsAccount(const QString& id, const QString& name, const QString& currencyCode,
        const QString& amount, const QString& annualRate, int payout, int basis,
        const QString& startDate, int paymentDay);
    const QString& totalBalanceText() const noexcept { return totalBalanceText_; }
    bool isHistoryLoading() const noexcept { return historyLoading_; }
    bool isHistoryLoadingMore() const noexcept
    {
        return historyLoading_ && !historyReplace_ && !historyReloadPending_;
    }
    bool historyHasMore() const noexcept { return historyHasMore_; }
    bool isCommandPending() const noexcept { return commandPending_; }
    bool canAddOperation() const noexcept;
    bool canTransfer() const noexcept;
    QString historyCaption() const;
    QString historyAccountId() const;
    QString historyCategoryId() const;
    QString historyCategoryName() const;
    QString historySearchText() const { return historyFilter_.searchText; }
    int historyOperationType() const noexcept { return historyFilter_.type; }
    const QVariantMap& historyDays() const noexcept { return historyDays_; }
    void setHistoryAccountId(const QString& id);
    void setHistorySearchText(const QString& text);
    void setHistoryOperationType(int type);
    QString accountsCaption() const;
    QString baseCurrencyCode() const;
    int baseCurrencyIndex() const;
    QStringList currencyCodes() const;

    QAbstractItemModel* accountsModel() noexcept { return &accounts_; }
    QAbstractItemModel* categoriesModel() noexcept { return &categories_; }
    QAbstractItemModel* incomeCategoriesModel() noexcept { return &incomeCategories_; }
    QAbstractItemModel* expenseCategoriesModel() noexcept { return &expenseCategories_; }
    QAbstractItemModel* historyModel() noexcept { return &history_; }

    QAbstractItemModel* expenseSummaryModel() noexcept { return &expenseSummary_; }
    const QString& expenseTotalText() const noexcept { return expenseTotalText_; }
    QString expenseSummaryCaption() const;

    Q_INVOKABLE QString currentDateText() const;
    Q_INVOKABLE bool setBaseCurrencyCode(const QString& code);
    Q_INVOKABLE void refresh();
    Q_INVOKABLE void reloadHistory();
    Q_INVOKABLE void loadMoreHistory();
    Q_INVOKABLE void filterHistory(const QString& accountId, const QString& categoryId);
    Q_INVOKABLE void resetHistoryFilters();

    Q_INVOKABLE bool createAccount(const QString& name, int type,
        const QString& currencyCode, const QString& openingBalance,
        const QString& creditLimit, bool includeDebtInTotal = true);
    Q_INVOKABLE bool createCategory(const QString& name, int type);
    Q_INVOKABLE bool updateAccount(const QString& id, const QString& name,
        int type, const QString& currencyCode, const QString& openingBalance,
        const QString& creditLimit, bool includeDebtInTotal = true);
    Q_INVOKABLE bool updateCategory(const QString& id, const QString& name, int type);
    Q_INVOKABLE bool updateOperation(const QString& id, int type,
        const QString& accountId, const QString& secondaryId,
        const QString& amount, const QString& date, const QString& description);
    Q_INVOKABLE bool addIncome(const QString& accountId, const QString& categoryId,
        const QString& amount, const QString& date, const QString& description);
    Q_INVOKABLE bool addExpense(const QString& accountId, const QString& categoryId,
        const QString& amount, const QString& date, const QString& description);
    Q_INVOKABLE bool transfer(const QString& fromAccountId, const QString& toAccountId,
        const QString& amount, const QString& date, const QString& description);
    Q_INVOKABLE bool removeAccount(const QString& id);
    Q_INVOKABLE bool removeCategory(const QString& id);
    Q_INVOKABLE bool removeOperation(const QString& id);

signals:
    void selectedAssetChanged();
    void assetBalancesChanged();
    void readyChanged();
    void totalBalanceChanged();
    void expenseSummaryChanged();
    void historyStateChanged();
    void historyFilterChanged();
    void historyCategoryNameChanged();
    void commandStateChanged();
    void availabilityChanged();
    void accountsChanged();
    void baseCurrencyChanged();
    void commandFinished(const QString& commandName, const QString& id);
    void errorOccurred(const QString& message);

private:
    static QStringList accountRoles();
    void rebuildAccountViews();
    void requestHistoryPage();
    void historyFilterUpdated();
    void acceptHistoryPage(const services::OperationPage& page);
    void historyRequestFailed();
    void reloadHistoryKeepingRows();
    void reloadExpenseSummary();
    bool finishExpenseSummaryRequest();
    bool executeUiCommand(const QString& name, const std::function<void()>& action);
    qint64 readAccountAmount(const QString& accountId, const QString& amount) const;

    services::LedgerService& service_;
    services::SettingsService& settings_;

    int selectedAsset_ = 0;
    QString fiatBalanceText_ = QStringLiteral("—");
    QString cryptoBalanceText_;
    QString investmentBalanceText_ = QStringLiteral("—");
    QString totalCurrencyCode_;
    int totalDecimalPlaces_ = 0;
    QString totalBalanceText_;
    bool ready_ = false;
    bool historyLoading_ = false;
    bool historyHasMore_ = false;
    bool historyReplace_ = true;
    bool historyReloadPending_ = false;
    bool historyFailed_ = false;
    bool historyHasResult_ = false;
    services::OperationFilter historyFilter_;
    QVariantMap historyDays_;
    qint64 historyNextOffset_ = 0;
    qint64 historyReloadLimit_ = 0;
    qint64 historyPageSize_ = 50;
    qint64 historyTotalCount_ = 0;
    QUuid historyVersion_;
    bool commandPending_ = false;
    QString pendingCommand_;
    QHash<QUuid, int> accountDecimalPlaces_;
    QString expenseTotalText_;
    bool expenseSummaryLoading_ = false;
    bool expenseSummaryReloadPending_ = false;
    bool expenseSummaryFailed_ = false;

    ReadListModel accounts_{accountRoles(), this};
    ReadListModel visibleAccounts_{accountRoles(), this};
    ReadListModel categories_{{"id", "name", "type", "typeText", "initial"}, this};
    ReadListModel incomeCategories_{{"id", "name", "type", "typeText", "initial"}, this};
    ReadListModel expenseCategories_{{"id", "name", "type", "typeText", "initial"}, this};
    ReadListModel history_{{"id", "rowId", "dateText", "accountId", "secondaryId", "amountInput", "type", "typeText", "accountText",
        "secondaryAccountText", "categoryText", "primaryAmountText",
        "secondaryAmountText", "descriptionText", "iconText", "historyTitle", "historySubtitle",
        "historyAmountText", "historySecondaryAmountText", "valuationText", "receivedValuationText",
        "historyValuationText", "historySecondaryValuationText", "automaticInterest"}, this, QStringLiteral("rowId")};
    ReadListModel expenseSummary_{{"id", "name", "amountText", "shareText",
        "isOther", "startAngle", "sweepAngle"}, this};
};

} // namespace interfaces
