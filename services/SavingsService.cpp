#include "SavingsService.h"
#include "Database.h"
#include "Ledger.h"
#include "SavingsCalculator.h"

#include <QDateTime>
#include <QTimeZone>
#include <map>
#include <algorithm>
#include <stdexcept>

namespace services {
using namespace core::model;

QDate SavingsService::today()
{
    return QDateTime::currentDateTimeUtc().toTimeZone(QTimeZone("Europe/Moscow")).date();
}

QUuid SavingsService::create(const QString& name, const QString& code, qint64 amountMinor,
                            const SavingsTerms& terms)
{
    if (terms.start() > today() || terms.closed().isValid())
        throw std::invalid_argument("Начало расчёта не может быть в будущем");
    Account account(QUuid::createUuid(), name, AccountType::Savings,
                    Money::fromMinorUnits(amountMinor, Currency::fromCode(code.toStdString())));
    auto candidate = ledger_;
    candidate.addAccount(account);
    candidate.setSavingsTerms(account.id(), terms);
    database_.saveAccount(account);
    database_.saveSavingsTerms(account.id(), terms);
    ledger_.swap(candidate);
    return account.id();
}

QUuid SavingsService::update(const QUuid& id, const QString& name, const QString& code,
                            qint64 amountMinor, const SavingsTerms& terms)
{
    const auto& old = ledger_.account(id);
    const auto found = ledger_.savingsTerms().constFind(id);
    if (old.type() != AccountType::Savings || found == ledger_.savingsTerms().cend())
        throw std::invalid_argument("Накопительный счёт не найден");
    if (!found->sameContract(terms))
        throw std::invalid_argument("Тип и порядок выплат изменить нельзя. Создайте новый накопительный счёт");
    auto candidate = ledger_;
    const Account account(id, name, AccountType::Savings,
        Money::fromMinorUnits(amountMinor, Currency::fromCode(code.toStdString())), old.isArchived());
    candidate.validateAccountUpdate(account);
    const auto updated = found->withRate(today(), terms.annualRate(today()));
    candidate.applyAccountUpdate(account);
    candidate.setSavingsTerms(id, updated);
    database_.saveAccount(account);
    database_.saveSavingsTerms(id, updated);
    ledger_.swap(candidate);
    return id;
}

bool SavingsService::synchronize(QDate today)
{
    const auto accounts = ledger_.accounts();
    auto categories = ledger_.categories();
    std::vector<Operation> manual;
    std::map<QUuid, Operation> oldPayments;
    for (qint64 i = 0; i < ledger_.operationCount(); ++i) {
        const auto& operation = ledger_.operationAt(static_cast<std::size_t>(i));
        if (operation.isSavingsInterest()) oldPayments.emplace(operation.id(), operation);
        else manual.push_back(operation);
    }
    static const QUuid interestCategory(QStringLiteral("{a76a8d36-5e5e-4b3a-a821-779ab977fe4d}"));
    std::map<QUuid, Operation> payments;
    for (const auto& account : accounts) {
        if (account.type() != AccountType::Savings) continue;
        const auto found = ledger_.savingsTerms().constFind(account.id());
        if (found == ledger_.savingsTerms().cend())
            throw std::runtime_error("Не найдены условия накопительного счёта");
        for (const auto& payment : SavingsCalculator::payments(account, *found, manual, today)) {
            const auto id = QUuid::createUuidV5(account.id(), payment.date.toString(Qt::ISODate).toUtf8());
            payments.emplace(id, Operation(id, payment.date,
                Operation::Income{account.id(), interestCategory,
                    Money::fromMinorUnits(payment.amountMinor, account.currency())},
                QStringLiteral("Проценты по накопительному счёту"), true));
        }
    }
    bool changed = payments.size() != oldPayments.size();
    if (!payments.empty()) {
        const auto exists = std::any_of(categories.begin(), categories.end(),
            [](const Category& category) { return category.id() == interestCategory; });
        if (!exists) {
            const Category category(interestCategory, QStringLiteral("Проценты по накопительным счетам"), CategoryType::Income);
            database_.saveCategory(category);
            categories.push_back(category);
            changed = true;
        }
    }
    for (const auto& [id, operation] : oldPayments)
        if (!payments.contains(id)) { database_.removeOperation(id); changed = true; }
    // Сохраняем порядок уже существующих операций. UUID выплаты стабилен при перерасчёте.
    std::vector<Operation> all;
    std::map<QUuid, bool> included;
    for (qint64 i = 0; i < ledger_.operationCount(); ++i) {
        const auto& old = ledger_.operationAt(static_cast<std::size_t>(i));
        if (!old.isSavingsInterest()) all.push_back(old);
        else if (const auto found = payments.find(old.id()); found != payments.end()) {
            all.push_back(found->second);
            included.emplace(old.id(), true);
        }
    }
    for (const auto& [id, operation] : payments) {
        const auto old = oldPayments.find(id);
        if (old == oldPayments.end()
            || std::get<Operation::Income>(old->second.details()).amount
                != std::get<Operation::Income>(operation.details()).amount) {
            database_.saveOperation(operation);
            changed = true;
        }
        if (!included.contains(id)) all.push_back(operation);
    }
    if (changed) {
        auto candidate = Ledger::fromStoredData(accounts, categories, all);
        candidate.setExchangeRates(ledger_.exchangeRates());
        for (auto it = ledger_.savingsTerms().cbegin(); it != ledger_.savingsTerms().cend(); ++it)
            candidate.setSavingsTerms(it.key(), it.value());
        for (auto it = ledger_.depositTerms().cbegin(); it != ledger_.depositTerms().cend(); ++it)
            candidate.setDepositTerms(it.key(), it.value());
        ledger_.swap(candidate);
    }
    return changed;
}

} // namespace services
