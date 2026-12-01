#include "LedgerPresentation.h"
#include "SavingsService.h"

#include <QLocale>
#include <QTextBoundaryFinder>

namespace interfaces::presentation {

namespace {

QString idText(const QUuid& id)
{
    return id.toString(QUuid::WithoutBraces);
}

QString symbol(const QString& code)
{
    if (code == QStringLiteral("RUB")) return QStringLiteral("₽");
    if (code == QStringLiteral("USD")) return QStringLiteral("$");
    if (code == QStringLiteral("EUR")) return QStringLiteral("€");
    if (code == QStringLiteral("CNY")) return QStringLiteral("¥");
    return code;
}

QString initial(const QString& name)
{
    const auto trimmed = name.trimmed();
    QTextBoundaryFinder finder(QTextBoundaryFinder::Grapheme, trimmed);
    const auto end = finder.toNextBoundary();
    return end > 0 ? trimmed.left(end).toUpper() : QString{};
}

QString accountTypeText(core::model::AccountType type)
{
    switch (type) {
    case core::model::AccountType::Cash:
        return QStringLiteral("Наличные");
    case core::model::AccountType::DebitCard:
        return QStringLiteral("Дебетовая карта");
    case core::model::AccountType::CreditCard:
        return QStringLiteral("Кредитная карта");
    case core::model::AccountType::Deposit:
        return QStringLiteral("Вклад");
    case core::model::AccountType::Savings:
        return QStringLiteral("Накопительный счёт");
    case core::model::AccountType::Bybit:
        return QStringLiteral("Bybit");
    }
    return {};
}

} // namespace

QString money(qint64 minor, int decimals, const QString& currencyCode)
{
    QString digits = QString::number(minor);
    const bool negative = digits.startsWith(QLatin1Char('-'));
    if (negative) digits.remove(0, 1);

    while (digits.size() <= decimals) digits.prepend(QLatin1Char('0'));

    QString fraction;
    if (decimals > 0) {
        fraction = digits.right(decimals);
        digits.chop(decimals);
    }

    for (qsizetype i = digits.size() - 3; i > 0; i -= 3) {
        digits.insert(i, QChar(0x202f));
    }

    if (decimals > 0) digits += QLatin1Char(',') + fraction;
    if (negative) digits.prepend(QChar(0x2212));

    return digits + QChar(0x00a0) + symbol(currencyCode);
}

QString editableAmount(qint64 minor, int decimals)
{
    QString digits = QString::number(minor);
    const bool negative = digits.startsWith(QLatin1Char('-'));
    if (negative) digits.remove(0, 1);
    while (digits.size() <= decimals) digits.prepend(QLatin1Char('0'));
    if (decimals > 0) digits.insert(digits.size() - decimals, QLatin1Char(','));
    if (negative) digits.prepend(QLatin1Char('-'));
    return digits;
}

QString accountsCaption(int count)
{
    const int lastHundred = count % 100;
    const int lastDigit = count % 10;
    QString word = QStringLiteral("счетов");

    if (lastHundred < 11 || lastHundred > 14) {
        if (lastDigit == 1) word = QStringLiteral("счет");
        else if (lastDigit >= 2 && lastDigit <= 4) word = QStringLiteral("счета");
    }

    return QString::number(count) + QLatin1Char(' ') + word;
}

QVariantMap accountRow(const services::AccountData& account)
{
    const bool credit = account.type == core::model::AccountType::CreditCard;
    const auto text = [&account](qint64 amount) {
        return money(amount, account.decimalPlaces, account.currencyCode);
    };

    QString rateText;
    if (account.savings || account.deposit) {
        const auto rate = account.deposit ? account.deposit->annualRate(services::SavingsService::today())
                                          : account.savings->annualRate(services::SavingsService::today());
        rateText = editableAmount(rate, 4);
        while (rateText.endsWith(QLatin1Char('0'))) rateText.chop(1);
        if (rateText.endsWith(QLatin1Char(','))) rateText.chop(1);
    }
    return {
        {"depositPayout", account.deposit ? static_cast<int>(account.deposit->payout()) : 1},
        {"depositFirstDate", account.deposit ? account.deposit->firstPayment().toString(operationDateFormat) : QString{}},
        {"depositMaturityDate", account.deposit ? account.deposit->maturity().toString(operationDateFormat) : QString{}},
        {"depositReplenishable", account.deposit && account.deposit->replenishable()},
        {"depositWithdrawable", account.deposit && account.deposit->withdrawable()},
        {"depositCapitalized", !account.deposit || account.deposit->capitalized()},
        {"depositRecipientId", account.deposit ? idText(account.deposit->recipient()) : QString{}},
        {"assetClass", account.assetClass},
        {"annualRateInput", rateText},
        {"savingsPayout", account.savings ? static_cast<int>(account.savings->payout()) : 0},
        {"savingsBasis", account.savings ? static_cast<int>(account.savings->basis()) : 0},
        {"savingsStartDate", account.savings ? account.savings->start().toString(operationDateFormat) : QString{}},
        {"savingsPaymentDay", account.savings ? account.savings->paymentDay() : 1},
        {"id", idText(account.id)},
        {"name", account.name},
        {"typeText", accountTypeText(account.type)},
        {"type", static_cast<int>(account.type)},
        {"openingInput", editableAmount(credit
            ? account.availableBalanceMinor - account.balanceMinor + account.openingBalanceMinor
            : account.openingBalanceMinor, account.decimalPlaces)},
        {"limitInput", editableAmount(account.creditLimitMinor, account.decimalPlaces)},
        {"currencyCode", account.currencyCode},
        {"isCreditCard", credit},
        {"includeDebtInTotal", account.includeDebtInTotal},
        {"primaryLabel", credit ? QStringLiteral("ДОСТУПНО") : QStringLiteral("ОСТАТОК")},
        {"primaryText", text(credit ? account.availableBalanceMinor : account.balanceMinor)},
        {"balanceText", text(account.balanceMinor)},
        {"creditLimitText", text(account.creditLimitMinor)},
        {"debtText", text(account.debtMinor)}
    };
}

QVariantMap categoryRow(const services::CategoryData& category)
{
    const bool income = category.type == core::model::CategoryType::Income;
    return {
        {"id", idText(category.id)},
        {"name", category.name},
        {"type", static_cast<int>(category.type)},
        {"typeText", income ? QStringLiteral("Доход") : QStringLiteral("Расход")},
        {"initial", initial(category.name)}
    };
}

QVariantMap operationRow(const services::OperationData& operation, const QUuid& historyAccountId)
{
    const bool income = operation.type == services::OperationType::Income;
    const bool transfer = operation.type == services::OperationType::Transfer;

    const bool receiving = transfer && operation.incomingTransfer;
    const auto amount = money(receiving ? operation.receivedAmountMinor : operation.amountMinor,
        receiving ? operation.receivedDecimalPlaces : operation.decimalPlaces,
        receiving ? operation.receivedCurrencyCode : operation.currencyCode);
    const auto sign = income || receiving ? QStringLiteral("+") : QStringLiteral("−");
    const auto primary = sign + amount;
    const auto& valuationMinor = receiving ? operation.receivedValuationMinor : operation.valuationMinor;
    const auto primaryValuation = valuationMinor
        ? sign + money(*valuationMinor, operation.valuationDecimalPlaces, operation.valuationCurrencyCode)
        : QString{};
    const auto& accountName = receiving ? operation.toAccountName : operation.accountName;
    const auto counterparty = transfer
        ? (receiving ? QStringLiteral("← ") + operation.accountName
                     : QStringLiteral("→ ") + operation.toAccountName) : QString{};

    QString subtitle;
    if (transfer) {
        subtitle = accountName + QLatin1Char('\n') + counterparty;
    } else {
        subtitle = historyAccountId.isNull() ? accountName : QString{};
    }
    if (!operation.description.isEmpty()) {
        if (!subtitle.isEmpty()) subtitle += QStringLiteral(" · ");
        subtitle += operation.description;
    }
    const auto rowId = idText(operation.id) + (transfer
        ? (receiving ? QStringLiteral(":in") : QStringLiteral(":out")) : QString{});

    return {
        {"id", idText(operation.id)},
        {"rowId", rowId},
        {"dateText", operation.date.toString(operationDateFormat)},
        {"accountId", idText(operation.accountId)},
        {"secondaryId", idText(transfer ? operation.toAccountId : operation.categoryId)},
        {"amountInput", editableAmount(operation.amountMinor, operation.decimalPlaces)},
        {"type", static_cast<int>(operation.type)},
        {"automaticInterest", operation.automaticInterest},
        {"typeText", transfer ? QStringLiteral("Перевод")
                             : income ? QStringLiteral("Доход") : QStringLiteral("Расход")},
        {"accountText", accountName},
        {"secondaryAccountText", counterparty},
        {"categoryText", transfer ? QStringLiteral("—") : operation.categoryName},
        {"primaryAmountText", primary},
        {"secondaryAmountText", QString{}},
        {"descriptionText", operation.description},
        {"iconText", transfer ? QStringLiteral("↔") : initial(operation.categoryName)},
        {"historyTitle", transfer ? QStringLiteral("Перевод") : operation.categoryName},
        {"historySubtitle", subtitle},
        {"historyAmountText", primary},
        {"historySecondaryAmountText", QString{}},
        {"valuationText", primaryValuation},
        {"receivedValuationText", QString{}},
        {"historyValuationText", primaryValuation},
        {"historySecondaryValuationText", QString{}}
    };
}

QVariantMap operationDayRow(const services::OperationDayData& day,
    int decimals, const QString& currencyCode)
{
    const QLocale locale(QLocale::Russian, QLocale::Russia);
    const auto fullDate = locale.toString(day.date, QStringLiteral("d MMMM"));
    auto month = fullDate.mid(fullDate.indexOf(QLatin1Char(' ')) + 1);
    if (day.date.year() != QDate::currentDate().year()) {
        month += QLatin1Char(' ') + QString::number(day.date.year());
    }
    return {
        {"dayText", QString::number(day.date.day())},
        {"monthText", month},
        {"totalText", day.available ? (day.totalMinor > 0 ? QStringLiteral("+") : QString{})
            + money(day.totalMinor, decimals, currencyCode) : QString{}},
        {"negative", day.totalMinor < 0},
        {"positive", day.totalMinor > 0}
    };
}

QVariantList expenseSummaryRows(const services::ExpenseSummary& summary,
    int decimals, const QString& currencyCode)
{
    QVariantList rows;
    rows.reserve(static_cast<qsizetype>(summary.categories.size()));
    const QLocale locale(QLocale::Russian, QLocale::Russia);
    long double cumulativeWeight = 0;

    for (const auto& category : summary.categories) {
        const auto share = category.weight / summary.totalWeight;
        const auto percent = static_cast<double>(share * 100);
        const auto shareText = percent < 0.1
            ? QStringLiteral("< 0,1 %")
            : locale.toString(percent, 'f', 1) + QStringLiteral(" %");
        const auto amountText = category.amountMinor == 0
            ? QStringLiteral("< ") + money(1, decimals, currencyCode)
            : money(category.amountMinor, decimals, currencyCode);

        const bool other = category.id.isNull();
        rows.push_back(QVariantMap{
            {"id", idText(category.id)},
            {"name", other ? QStringLiteral("Прочее") : category.name},
            {"amountText", amountText},
            {"shareText", shareText},
            {"isOther", other},
            {"startAngle", static_cast<double>(360 * cumulativeWeight / summary.totalWeight - 90)},
            {"sweepAngle", static_cast<double>(360 * share)}
        });
        cumulativeWeight += category.weight;
    }

    return rows;
}

} // namespace interfaces::presentation
