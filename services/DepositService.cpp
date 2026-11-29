#include "DepositService.h"
#include "Database.h"
#include "Ledger.h"
#include "DepositCalculator.h"
#include <algorithm>
#include <stdexcept>

namespace services {
using namespace core::model;
QUuid DepositService::create(const QString& name, const QString& currency, qint64 amount, const DepositTerms& terms)
{
    if (amount <= 0) throw std::invalid_argument("Сумма вклада должна быть больше нуля");
    Account account(QUuid::createUuid(), name, AccountType::Deposit,
        Money::fromMinorUnits(amount, Currency::fromCode(currency.toStdString())));
    if (!terms.capitalized()) {
        const auto& recipient = ledger_.account(terms.recipient());
        if (recipient.isArchived() || recipient.assetClass() != 0 || recipient.currency() != account.currency())
            throw std::invalid_argument("Выберите действующий фиатный счёт в валюте вклада");
    }
    auto candidate = ledger_;
    candidate.addAccount(account);
    candidate.setDepositTerms(account.id(), terms);
    database_.saveAccount(account);
    database_.saveDepositTerms(account.id(), terms);
    ledger_.swap(candidate);
    return account.id();
}
QUuid DepositService::update(const QUuid& id, const QString& name, qint64 annualUnits, QDate today)
{
    const auto& old = ledger_.account(id);
    const auto it = ledger_.depositTerms().constFind(id);
    if (old.type() != AccountType::Deposit || old.isArchived() || it == ledger_.depositTerms().cend())
        throw std::invalid_argument("Вклад не найден или находится в архиве");
    const auto terms = it->withRate(today, annualUnits);
    Account updated(id, name, old.type(), old.openingBalance());
    ledger_.validateAccountUpdate(updated);
    database_.saveAccount(updated);
    database_.saveDepositTerms(id, terms);
    ledger_.applyAccountUpdate(updated);
    ledger_.setDepositTerms(id, terms);
    return id;
}
bool DepositService::synchronize(QDate today)
{
    static const QUuid categoryId(QStringLiteral("{918982e1-3d68-4ccf-b30c-306ce9c60bf5}"));
    bool changed = false;
    for (const auto& account : ledger_.accounts()) {
        if (account.type() != AccountType::Deposit || account.isArchived()) continue;
        const auto it = ledger_.depositTerms().constFind(account.id());
        if (it == ledger_.depositTerms().cend()) throw std::runtime_error("Не найдены условия вклада");
        std::vector<Operation> operations;
        for (qint64 i = 0; i < ledger_.operationCount(); ++i) operations.push_back(ledger_.operationAt(i));
        const auto payments = DepositCalculator::payments(account, *it, operations, today);
        if (payments.empty()) continue;
        const auto categories = ledger_.categories();
        if (std::none_of(categories.begin(), categories.end(), [](const Category& c) { return c.id() == categoryId; })) {
            const Category category(categoryId, QStringLiteral("Проценты по вкладам"), CategoryType::Income);
            database_.saveCategory(category); ledger_.addCategory(category);
        }
        for (const auto& payment : payments) {
            const auto id = QUuid::createUuidV5(account.id(), QByteArray("deposit:") + payment.date.toString(Qt::ISODate).toUtf8());
            const Operation op(id, payment.date, Operation::Income{
                it->capitalized() ? account.id() : it->recipient(), categoryId,
                Money::fromMinorUnits(payment.amountMinor, account.currency())},
                QStringLiteral("Проценты по вкладу"), false, account.id());
            database_.saveOperation(op);
            ledger_.addOperation(op);
            changed = true;
        }
    }
    return changed;
}
} // namespace services
