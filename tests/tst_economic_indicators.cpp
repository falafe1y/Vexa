#include "CbrIndicatorsClient.h"
#include "EconomicIndicatorsInterface.h"

#include <QGuiApplication>
#include <QNetworkProxy>
#include <QNetworkReply>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

#include <stdexcept>

using Client = api::CbrIndicatorsClient;
using Kind = Client::Kind;

namespace {
QByteArray soap(const QByteArray& rows, bool rate)
{
    const QByteArray method = rate ? "KeyRateXML" : "InflationXML";
    const QByteArray root = rate ? "KeyRate" : "Infl";
    return "<s:Envelope xmlns:s=\"http://schemas.xmlsoap.org/soap/envelope/\"><s:Body><"
        + method + "Response xmlns=\"http://web.cbr.ru/\"><" + method + "Result><" + root
        + " xmlns=\"\">" + rows + "</" + root + "></" + method + "Result></" + method
        + "Response></s:Body></s:Envelope>";
}
QByteArray rate(const char* date, const char* value)
{
    return QByteArray("<KR><DT>") + date + "T00:00:00+03:00</DT><Rate>" + value + "</Rate></KR>";
}
QByteArray inflation(const char* date, const char* value)
{
    return QByteArray("<RI><DTS>") + date + "</DTS><KeyRate>14.00</KeyRate><infVal>" + value
        + "</infVal><AimVal>4.00</AimVal></RI>";
}
}

class EconomicIndicatorsTest final : public QObject
{
    Q_OBJECT
private slots:
    void initTestCase()
    {
        // Сетевые проверки завершаются на закрытом местном порту и не обращаются к ЦБ.
        QNetworkProxy::setApplicationProxy(QNetworkProxy(QNetworkProxy::HttpProxy, QStringLiteral("127.0.0.1"), 1));
    }

    void latestRateRegardlessOfOrder()
    {
        const auto xml = soap(rate("2026-11-20", "15.50") + rate("2026-11-27", "14.00")
            + rate("2026-11-23", "14.25"), true);
        const auto result = Client::parse(xml, Kind::KeyRate, QDate(2026, 11, 27));
        QCOMPARE(result.date, QDate(2026, 11, 27));
        QCOMPARE(result.hundredths, 1400);
    }

    void weekendAndFutureRate()
    {
        const auto xml = soap(rate("2026-11-30", "13.00") + rate("2026-11-27", "14.00"), true);
        const auto result = Client::parse(xml, Kind::KeyRate, QDate(2026, 11, 29));
        QCOMPARE(result.date, QDate(2026, 11, 27));
        QCOMPARE(result.hundredths, 1400);
    }

    void inflationUsesActualMonthAndCorrectField()
    {
        const auto xml = soap(inflation("12.2025", "7.00") + inflation("10.2026", "6.87")
            + inflation("01.2026", "6.00"), false);
        const auto result = Client::parse(xml, Kind::Inflation, QDate(2026, 11, 27));
        QCOMPARE(result.date, QDate(2026, 10, 1));
        QCOMPARE(result.hundredths, 687);
    }

    void deflationAndZero()
    {
        QCOMPARE(Client::parse(soap(inflation("10.2026", "-0.15"), false),
            Kind::Inflation, QDate(2026, 11, 27)).hundredths, -15);
        QCOMPARE(Client::parse(soap(rate("2026-11-27", "0.00"), true),
            Kind::KeyRate, QDate(2026, 11, 27)).hundredths, 0);
    }

    void invalidResponses_data()
    {
        QTest::addColumn<QByteArray>("xml");
        QTest::addColumn<bool>("isRate");
        QTest::newRow("empty") << QByteArray{} << true;
        QTest::newRow("soap-fault") << QByteArray("<Envelope><Fault>Unavailable</Fault></Envelope>") << true;
        QTest::newRow("truncated") << soap(rate("2026-11-27", "14.00"), true).chopped(10) << true;
        QTest::newRow("invalid-date") << soap(rate("2026-02-30", "14.00"), true) << true;
        QTest::newRow("bad-rate") << soap(rate("2026-11-27", "NaN"), true) << true;
        QTest::newRow("negative-rate") << soap(rate("2026-11-27", "-1.00"), true) << true;
        QTest::newRow("future-only") << soap(rate("2026-11-30", "14.00"), true) << true;
        QTest::newRow("missing-inflation") << soap("<RI><DTS>10.2026</DTS><KeyRate>14.00</KeyRate></RI>", false) << false;
        QTest::newRow("wrong-service") << soap(inflation("10.2026", "6.87"), false) << true;
        QTest::newRow("doctype") << QByteArray("<!DOCTYPE test>") + soap(rate("2026-11-27", "14.00"), true) << true;
        QTest::newRow("oversized") << QByteArray(1024 * 1024 + 1, 'x') << true;
    }

    void invalidResponses()
    {
        QFETCH(QByteArray, xml);
        QFETCH(bool, isRate);
        QVERIFY_THROWS_EXCEPTION(std::runtime_error,
            (void)Client::parse(xml, isRate ? Kind::KeyRate : Kind::Inflation, QDate(2026, 11, 27)));
    }

    void independentCacheAndPresentation()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const auto path = directory.filePath(QStringLiteral("indicators.ini"));
        {
            services::EconomicIndicatorsService service(path);
            interfaces::EconomicIndicatorsInterface ui(service);
            QCOMPARE(ui.keyRateText(), QStringLiteral("Нет данных"));
            QCOMPARE(ui.inflationText(), QStringLiteral("Нет данных"));
            auto* client = service.findChild<Client*>();
            QVERIFY(client);
            QSignalSpy changed(&ui, &interfaces::EconomicIndicatorsInterface::changed);
            emit client->keyRateReceived(QDate(2026, 11, 27), 1400);
            QCOMPARE(changed.count(), 1);
            QCOMPARE(ui.keyRateText(), QStringLiteral("14,00 %"));
            QCOMPARE(ui.inflationText(), QStringLiteral("Нет данных"));
            emit client->inflationReceived(QDate(2026, 10, 1), 687);
            QCOMPARE(changed.count(), 2);
            QCOMPARE(ui.inflationText(), QStringLiteral("6,87 %"));
            QVERIFY(ui.inflationCaption().contains(QStringLiteral("октябрь 2026")));
            QVERIFY(ui.keyRateCaption().contains(QStringLiteral("27.11.2026")));
            emit client->failed(QStringLiteral("Нет соединения"));
            QCOMPARE(ui.inflationText(), QStringLiteral("6,87 %"));
        }
        services::EconomicIndicatorsService reopened(path);
        QCOMPARE(reopened.keyRate().hundredths, 1400);
        QCOMPARE(reopened.inflation().date, QDate(2026, 10, 1));
        QCOMPARE(reopened.inflation().hundredths, 687);
    }

    void dailyRequestsUseMoscowDateAndSurviveRestart()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const auto path = directory.filePath(QStringLiteral("indicators.ini"));
        const auto beforeMidnight = QDateTime::fromString(QStringLiteral("2026-11-27T20:59:00Z"), Qt::ISODate);
        const auto afterMidnight = beforeMidnight.addSecs(60);
        {
            services::EconomicIndicatorsService service(path);
            auto* manager = service.findChild<QNetworkAccessManager*>();
            QVERIFY(manager);
            QSignalSpy replies(manager, &QNetworkAccessManager::finished);
            service.check(beforeMidnight);
            QTRY_COMPARE(replies.count(), 2);
            service.check(beforeMidnight);
            QTest::qWait(20);
            QCOMPARE(replies.count(), 2);
            QSettings saved(path, QSettings::IniFormat);
            QCOMPARE(saved.value(QStringLiteral("schedule/lastAttemptDate")).toString(), QStringLiteral("2026-11-27"));
        }
        services::EconomicIndicatorsService reopened(path);
        auto* manager = reopened.findChild<QNetworkAccessManager*>();
        QVERIFY(manager);
        QSignalSpy replies(manager, &QNetworkAccessManager::finished);
        reopened.check(beforeMidnight);
        QTest::qWait(20);
        QCOMPARE(replies.count(), 0);
        reopened.check(afterMidnight);
        QTRY_COMPARE(replies.count(), 2);
        QSettings saved(path, QSettings::IniFormat);
        QCOMPARE(saved.value(QStringLiteral("schedule/lastAttemptDate")).toString(), QStringLiteral("2026-11-28"));
    }
};

int main(int argc, char** argv)
{
    QGuiApplication application(argc, argv);
    EconomicIndicatorsTest tests;
    return QTest::qExec(&tests, argc, argv);
}

#include "tst_economic_indicators.moc"
