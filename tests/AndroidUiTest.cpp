#include "AndroidUi.h"
#include "LedgerInterface.h"
#include "UpdateInterface.h"
#include "UpdateService.h"
#include <QGuiApplication>
#include <QJsonArray>
#include <QSignalSpy>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>

class AndroidUiTest : public QObject {
    Q_OBJECT
private slots:
    void roundTrip() {
        QTemporaryDir data;
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, data.path());
        services::LedgerService service;
        services::SettingsService settings;
        interfaces::LedgerInterface ledger(service, settings);
        services::UpdateService updater;
        interfaces::UpdateInterface updates(updater);
        mobile::AndroidUi ui(ledger, updates);
        QSignalSpy messages(&ui, &mobile::AndroidUi::messageReady);
        service.open(data.filePath("ledger.sqlite3"));
        QTRY_VERIFY_WITH_TIMEOUT(ledger.isReady(), 5000);
        ui.start();
        auto state = ui.snapshot();
        QVERIFY(state.value("accountsModel").isArray());
        QCOMPARE(state.value("currentVersion").toString(), updates.currentVersion());
        ui.dispatch({{"command","createAccount"},{"request",1},{"name","Кошелёк"},{"currency","RUB"},{"type",0},{"amount","1000"},{"limit","0"}});
        QTRY_COMPARE_WITH_TIMEOUT(ledger.accountsModel()->rowCount(), 1, 5000);
        QTRY_VERIFY(!ledger.isCommandPending());
        state = ui.snapshot();
        const auto account = state.value("accountsModel").toArray().at(0).toObject();
        const auto id = account.value("id").toString();
        QVERIFY(!id.isEmpty());
        QVERIFY(account.value("primaryText").toString().contains("1"));
        ui.dispatch({{"command","createCategory"},{"request",2},{"name","Еда"},{"type",1}});
        QTRY_COMPARE_WITH_TIMEOUT(ledger.expenseCategoriesModel()->rowCount(), 1, 5000);
        QTRY_VERIFY(!ledger.isCommandPending());
        const auto category=ui.snapshot().value("expenseCategoriesModel").toArray().at(0).toObject().value("id").toString();
        ui.dispatch({{"command","expense"},{"request",3},{"accountId",id},{"secondaryId",category},{"amount","123,45"},{"date",ledger.currentDateText()},{"description","Обед"}});
        QTRY_VERIFY(!ledger.isCommandPending());
        QTRY_VERIFY_WITH_TIMEOUT(!ledger.isHistoryLoading() && ledger.historyModel()->rowCount() == 1, 5000);
        state=ui.snapshot();
        const auto operation=state.value("historyModel").toArray().at(0).toObject();
        QCOMPARE(operation.value("descriptionText").toString(),QStringLiteral("Обед"));
        QVERIFY(!state.value("historyDays").toObject().isEmpty());
        ui.dispatch({{"command","account"},{"id",id}});
        QCOMPARE(ledger.historyAccountId(),id);
        QTRY_VERIFY(!ledger.isHistoryLoading());
        const auto revision=ui.snapshot().value("historyRevision").toInteger();
        ui.dispatch({{"command","more"},{"count",1},{"revision",revision-1}});
        QVERIFY(!ledger.isHistoryLoading());
        ui.dispatch({{"command","expense"},{"request",4},{"accountId",id},{"secondaryId",category},{"amount","wrong"},{"date",ledger.currentDateText()}});
        QTRY_VERIFY(!ledger.isCommandPending());
        bool error=false,success=false;
        for(const auto& arguments:messages){const auto result=arguments.at(0).toJsonObject().value("result").toObject();
            if(result.value("request").toInt()==4)error=!result.value("success").toBool()&&!result.value("error").toString().isEmpty();
            if(result.value("request").toInt()==3)success=result.value("success").toBool();}
        QVERIFY(error);QVERIFY(success);
        ui.dispatch({{"command","removeOperation"},{"request",5},{"id",operation.value("id")}});
        QTRY_VERIFY_WITH_TIMEOUT(!ledger.isCommandPending()&&!ledger.isHistoryLoading()&&ledger.historyModel()->rowCount()==0,5000);
        for (int i = 0; i < 60; ++i)
            service.addExpense(QUuid{id}, QUuid{category}, 100, QDate::currentDate(), QString::number(i));
        QTRY_VERIFY_WITH_TIMEOUT(!ledger.isHistoryLoading() && ledger.historyModel()->rowCount() == 50, 5000);
        QCoreApplication::processEvents();
        messages.clear();
        state = ui.snapshot();
        ui.dispatch({{"command", "more"}, {"count", 50}, {"revision", state.value("historyRevision")}});
        QTRY_VERIFY_WITH_TIMEOUT(!ledger.isHistoryLoading() && ledger.historyModel()->rowCount() == 60, 5000);
        QCoreApplication::processEvents();
        bool appended = false;
        for (const auto& arguments : messages) {
            const auto append = arguments.at(0).toJsonObject().value("historyAppend").toObject();
            if (!append.isEmpty()) {
                QCOMPARE(append.value("count").toInt(), 50);
                QCOMPARE(append.value("items").toArray().size(), 10);
                appended = true;
            }
        }
        QVERIFY(appended);
    }
};
QTEST_MAIN(AndroidUiTest)
#include "AndroidUiTest.moc"
