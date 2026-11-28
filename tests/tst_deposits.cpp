#include "DepositCalculator.h"
#include "DepositService.h"
#include "AccountService.h"
#include "OperationService.h"
#include "SavingsService.h"
#include "LedgerService.h"
#include "Database.h"
#include "Ledger.h"
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QtTest>
#include <stdexcept>

using namespace core::model;
namespace {
Currency rub() { return Currency::fromCode("RUB"); }
Account account(qint64 amount = 3650000) {
    return Account(QUuid::createUuid(), QStringLiteral("Вклад"), AccountType::Deposit, Money::fromMinorUnits(amount,rub()));
}
DepositTerms terms(bool cap = true, QUuid recipient = {}, DepositPayout payout = DepositPayout::Monthly,
    QDate first = QDate(2026,2,1), QDate end = {}) {
    const QDate opened(2026,1,15);
    return {opened,first,end,payout,false,false,cap,recipient,
        {{DepositTerms::periodStart(opened,first,payout),120000}}};
}
Operation payment(const Account& a, SavingsPayment p, QUuid target = {}) {
    return Operation(QUuid::createUuid(),p.date,Operation::Income{target.isNull()?a.id():target,QUuid::createUuid(),
        Money::fromMinorUnits(p.amountMinor,rub())},{},false,a.id());
}
Ledger load(core::db::Database& db) {
    auto ledger=Ledger::fromStoredData(db.loadAccounts(),db.loadCategories(),db.loadOperations());
    const auto deposits=db.loadDepositTerms();
    for(auto it=deposits.cbegin();it!=deposits.cend();++it)ledger.setDepositTerms(it.key(),it.value());
    const auto savings=db.loadSavingsTerms();
    for(auto it=savings.cbegin();it!=savings.cend();++it)ledger.setSavingsTerms(it.key(),it.value());
    return ledger;
}
}
class DepositTest final : public QObject
{
    Q_OBJECT
private slots:
    void firstPaymentIsFullMonth()
    {
        const auto a=account();
        const auto t=terms();
        QVERIFY(DepositCalculator::payments(a,t,{},QDate(2026,1,31)).empty());
        const auto p=DepositCalculator::payments(a,t,{},QDate(2026,2,1));
        QCOMPARE(p.size(),std::size_t(1));
        QCOMPARE(p[0].amountMinor,37200LL); // Весь январь, хотя вклад добавлен 15 января.
    }
    void paymentAnchorSurvivesShortMonth()
    {
        const auto t=terms(true,{},DepositPayout::Monthly,QDate(2026,1,31));
        QCOMPARE(t.paymentDate(1),QDate(2026,2,28));
        QCOMPARE(t.paymentDate(2),QDate(2026,3,31));
    }
    void leapYear()
    {
        const QDate first(2024,3,1),opened(2024,2,20);
        const DepositTerms t(opened,first,{},DepositPayout::Monthly,false,false,true,{},{{QDate(2024,2,1),100000}});
        const auto p=DepositCalculator::payments(account(3660000),t,{},first);
        QCOMPARE(p[0].amountMinor,29000LL);
    }
    void capitalizationAndExternalPayout()
    {
        const auto a=account();
        const auto cap=DepositCalculator::payments(a,terms(),{},QDate(2026,3,1));
        const auto external=DepositCalculator::payments(a,terms(false,QUuid::createUuid()),{},QDate(2026,3,1));
        QCOMPARE(cap.size(),std::size_t(2));
        QCOMPARE(cap[1].amountMinor,33942LL);
        QCOMPARE(external[1].amountMinor,33600LL);
    }
    void rateChangesOnlyFromEffectiveDay()
    {
        const auto a=account();
        const auto recipient=QUuid::createUuid();
        const auto initial=terms(false,recipient);
        const auto old=DepositCalculator::payments(a,initial,{},QDate(2026,2,1));
        const auto updated=initial.withRate(QDate(2026,2,15),240000);
        const auto next=DepositCalculator::payments(a,updated,{payment(a,old[0],recipient)},QDate(2026,3,1));
        QCOMPARE(next.size(),std::size_t(1));
        QCOMPARE(next[0].amountMinor,50400LL);
        QCOMPARE(next[0].date,QDate(2026,3,1));
        QCOMPARE(updated.annualRate(QDate(2026,2,14)),120000LL);
    }
    void noPaymentsAfterMaturity()
    {
        const auto a=account();const auto t=terms(true,{},DepositPayout::Monthly,QDate(2026,2,1),QDate(2026,3,15));
        const auto end=DepositCalculator::payments(a,t,{},QDate(2026,3,15));
        const auto later=DepositCalculator::payments(a,t,{},QDate(2027,1,1));
        QVERIFY(end==later);
        QCOMPARE(end.size(),std::size_t(3));
        QCOMPARE(end.back().date,QDate(2026,3,15));
    }
    void endOfTermAndDailyAndQuarterly()
    {
        const auto a=account();
        const auto t=terms(true,{},DepositPayout::AtMaturity,QDate(2026,4,15),QDate(2026,4,15));
        QCOMPARE(DepositCalculator::payments(a,t,{},QDate(2026,4,15)).size(),std::size_t(1));
        const auto daily=terms(true,{},DepositPayout::Daily,QDate(2026,1,16));
        QCOMPARE(DepositCalculator::payments(a,daily,{},QDate(2026,1,18)).size(),std::size_t(3));
        const auto quarterly=terms(true,{},DepositPayout::Quarterly,QDate(2026,4,1));
        QCOMPARE(DepositCalculator::payments(a,quarterly,{},QDate(2026,4,1))[0].amountMinor,108000LL);
    }
    void movementRestrictionsAndInsufficientFunds()
    {
        const auto a=account();const auto t=terms();const auto category=QUuid::createUuid();
        const Operation topup(QUuid::createUuid(),QDate(2026,1,20),Operation::Income{a.id(),category,Money::fromMinorUnits(100,rub())});
        const Operation withdrawal(QUuid::createUuid(),QDate(2026,1,20),Operation::Expense{a.id(),category,Money::fromMinorUnits(100,rub())});
        QVERIFY_THROWS_EXCEPTION(std::invalid_argument,(void)DepositCalculator::payments(a,t,{topup},QDate(2026,2,1)));
        QVERIFY_THROWS_EXCEPTION(std::invalid_argument,(void)DepositCalculator::payments(a,t,{withdrawal},QDate(2026,2,1)));
        const DepositTerms flexible(t.opened(),t.firstPayment(),{},t.payout(),true,true,true,{},t.rates());
        QVERIFY(!DepositCalculator::payments(a,flexible,{topup},QDate(2026,2,1)).empty());
        const Operation tooMuch(QUuid::createUuid(),QDate(2026,1,20),Operation::Expense{a.id(),category,Money::fromMinorUnits(5000000,rub())});
        QVERIFY_THROWS_EXCEPTION(std::invalid_argument,(void)DepositCalculator::payments(a,flexible,{tooMuch},QDate(2026,2,1)));
    }
    void presetsAndInvalidContracts()
    {
        QCOMPARE(DepositTerms::maturityFromTerm(QDate(2026,1,31),1),QDate(2026,2,28));
        QCOMPARE(DepositTerms::maturityFromTerm(QDate(2026,1,31),5),QDate(2029,1,31));
        QVERIFY(!DepositTerms::maturityFromTerm(QDate(2026,1,31),6).isValid());
        QVERIFY_THROWS_EXCEPTION(std::invalid_argument,(void)terms(false));
        QVERIFY_THROWS_EXCEPTION(std::invalid_argument,(void)terms(true,{},DepositPayout::AtMaturity));
        QVERIFY_THROWS_EXCEPTION(std::invalid_argument,(void)terms().withRate(QDate(2026,2,1),-1));
    }
    void storageAndSynchronizationAreIdempotent()
    {
        QTemporaryDir temp;QUuid id,recipient;
        const auto path=temp.filePath(QStringLiteral("ledger.sqlite3"));
        {
            core::db::Database db(path);Ledger ledger;
            recipient=services::AccountService(db,ledger).create(QStringLiteral("Карта"),AccountType::DebitCard,QStringLiteral("RUB"),0,0,true);
            services::DepositService deposits(db,ledger);
            id=deposits.create(QStringLiteral("Вклад"),QStringLiteral("RUB"),3650000,terms(false,recipient));
            deposits.create(QStringLiteral("Второй вклад"),QStringLiteral("RUB"),3650000,terms(false,recipient));
            QVERIFY(deposits.synchronize(QDate(2026,2,1)));
            QVERIFY(!deposits.synchronize(QDate(2026,2,1)));
            QCOMPARE(ledger.operationCount(),2LL);
            QCOMPARE(ledger.balance(recipient).minorUnits(),74400LL);
            QCOMPARE(ledger.balance(id).minorUnits(),3650000LL);
            const auto old=ledger.operationAt(0);
            deposits.update(id,QStringLiteral("Новое название"),240000,QDate(2026,2,15));
            deposits.synchronize(QDate(2026,3,1));
            QCOMPARE(ledger.operationAt(0).id(),old.id());
            QCOMPARE(std::get<Operation::Income>(ledger.operationAt(0).details()).amount,std::get<Operation::Income>(old.details()).amount);
            QVERIFY_THROWS_EXCEPTION(std::invalid_argument,(void)services::OperationService(db,ledger).remove(old.id()));
            QVERIFY_THROWS_EXCEPTION(std::invalid_argument,(void)services::AccountService(db,ledger).update(id,QStringLiteral("X"),AccountType::Deposit,QStringLiteral("RUB"),1,0,true));
            // Пересборка журнала накопительных счетов должна сохранять условия вкладов.
            services::SavingsService(db,ledger).create(QStringLiteral("Накопительный"),QStringLiteral("RUB"),100000,
                SavingsTerms(QDate(2026,2,1),SavingsPayout::Daily,SavingsBasis::DailyMinimum,1,{{QDate(2026,2,1),120000}}));
            services::SavingsService(db,ledger).synchronize(QDate(2026,2,2));
            QVERIFY(ledger.depositTerms().contains(id));
        }
        core::db::Database db(path);auto ledger=load(db);
        QCOMPARE(ledger.account(id).name(),QStringLiteral("Новое название"));
        QCOMPARE(ledger.depositTerms().constFind(id)->rates().size(),std::size_t(2));
        const auto count=ledger.operationCount();
        QVERIFY(!services::DepositService(db,ledger).synchronize(QDate(2026,3,1)));
        QCOMPARE(ledger.operationCount(),count);
        QSqlQuery check(QSqlDatabase::database());
        QVERIFY(check.exec(QStringLiteral("PRAGMA foreign_key_check")));
        QVERIFY(!check.next());
    }
    void migrationPreservesExistingAccounts()
    {
        QTemporaryDir temp;
        const auto path=temp.filePath(QStringLiteral("old.sqlite3"));
        const auto id=QUuid::createUuid();
        {
            auto old=QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"),QStringLiteral("old"));
            old.setDatabaseName(path);QVERIFY(old.open());
            QSqlQuery q(old);
            QVERIFY(q.exec(QStringLiteral("CREATE TABLE accounts (id TEXT PRIMARY KEY NOT NULL,name TEXT NOT NULL,"
                "type INTEGER NOT NULL CHECK(type IN(0,1,2,3)),currency_code TEXT NOT NULL,"
                "opening_balance_minor INTEGER NOT NULL,credit_limit_minor INTEGER NOT NULL DEFAULT 0,"
                "archived INTEGER NOT NULL,include_debt_in_total INTEGER NOT NULL DEFAULT 1)")));
            q.prepare(QStringLiteral("INSERT INTO accounts VALUES(?, 'Карта', 1, 'RUB', 50000, 0, 0, 1)"));
            q.addBindValue(id.toString(QUuid::WithoutBraces));QVERIFY(q.exec());
        }
        QSqlDatabase::removeDatabase(QStringLiteral("old"));
        core::db::Database db(path);auto ledger=load(db);
        QCOMPARE(ledger.balance(id).minorUnits(),50000LL);
        const auto deposit=services::DepositService(db,ledger).create(QStringLiteral("Вклад"),QStringLiteral("RUB"),100000,terms());
        QCOMPARE(ledger.account(deposit).type(),AccountType::Deposit);
        QCOMPARE(db.loadAccounts().size(),std::size_t(2));
    }
    void externalRecipientMustMatchCurrency()
    {
        QTemporaryDir temp;core::db::Database db(temp.filePath(QStringLiteral("ledger.sqlite3")));Ledger ledger;
        const auto euro=services::AccountService(db,ledger).create(QStringLiteral("EUR"),AccountType::DebitCard,QStringLiteral("EUR"),0,0,true);
        QVERIFY_THROWS_EXCEPTION(std::invalid_argument,(void)services::DepositService(db,ledger).create(
            QStringLiteral("Вклад"),QStringLiteral("RUB"),100000,terms(false,euro)));
    }
    void archivedInterestCategoryDoesNotStopPayments()
    {
        QTemporaryDir temp;core::db::Database db(temp.filePath(QStringLiteral("ledger.sqlite3")));Ledger ledger;
        services::DepositService deposits(db,ledger);
        deposits.create(QStringLiteral("Вклад"),QStringLiteral("RUB"),3650000,terms());
        deposits.synchronize(QDate(2026,2,1));
        const auto category=std::get<Operation::Income>(ledger.operationAt(0).details()).categoryId;
        ledger.archiveCategory(category);db.saveCategory(ledger.category(category));
        QVERIFY(deposits.synchronize(QDate(2026,3,1)));
        QCOMPARE(ledger.operationCount(),2LL);
    }
    void forbiddenTopupRollsBackDatabaseAndLedger()
    {
        QTemporaryDir temp;const auto path=temp.filePath(QStringLiteral("ledger.sqlite3"));
        QUuid id;
        {
            services::LedgerService service;
            QSignalSpy loaded(&service,&services::LedgerService::loaded);
            QSignalSpy success(&service,&services::LedgerService::commandSucceeded);
            QSignalSpy failed(&service,&services::LedgerService::commandFailed);
            service.open(path);QTRY_COMPARE(loaded.count(),1);
            service.createCategory(QStringLiteral("Доход"),CategoryType::Income);
            QTRY_COMPARE(success.count(),1);
            const auto category=success.at(0).at(1).toUuid();
            const auto today=services::SavingsService::today();const auto first=today.addMonths(1);
            const DepositTerms t(today,first,{},DepositPayout::Monthly,false,false,true,{},
                {{DepositTerms::periodStart(today,first,DepositPayout::Monthly),120000}});
            service.createDepositAccount(QStringLiteral("Вклад"),QStringLiteral("RUB"),100000,t);
            QTRY_COMPARE(success.count(),2);id=success.at(1).at(1).toUuid();
            service.addIncome(id,category,50000,today,QStringLiteral("Пополнение"));
            QTRY_COMPARE(failed.count(),1);
            QCOMPARE(success.count(),2);
        }
        core::db::Database db(path);auto ledger=load(db);
        QCOMPARE(ledger.balance(id).minorUnits(),100000LL);
        QCOMPARE(ledger.operationCount(),0LL);
    }
};
QTEST_GUILESS_MAIN(DepositTest)
#include "tst_deposits.moc"
