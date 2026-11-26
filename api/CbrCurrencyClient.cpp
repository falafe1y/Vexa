#include "CbrCurrencyClient.h"

#include <QNetworkReply>
#include <QRegularExpression>
#include <QTimer>
#include <QUrlQuery>
#include <QXmlStreamReader>

#include <stdexcept>
#include <utility>

namespace api {
namespace {
constexpr qint64 responseLimit = 1024 * 1024;

qint64 price(const QString& value)
{
    static const QRegularExpression format(QStringLiteral("^[0-9]{1,9},[0-9]{1,4}$"));
    if (!format.match(value).hasMatch()) throw std::runtime_error("Invalid CBR price");
    const auto parts = value.split(QLatin1Char(','));
    return parts[0].toLongLong() * 10000
        + parts[1].leftJustified(4, QLatin1Char('0')).toLongLong();
}
} // namespace

CbrCurrencyClient::CbrCurrencyClient(QObject* parent) : QObject(parent) {}

void CbrCurrencyClient::request(QDate date)
{
    if (pending_) return;
    QUrl url(QStringLiteral("https://www.cbr.ru/scripts/XML_daily.asp"));
    if (date.isValid()) {
        QUrlQuery query;
        query.addQueryItem(QStringLiteral("date_req"), date.toString(QStringLiteral("dd/MM/yyyy")));
        url.setQuery(query);
    }
    QNetworkRequest request(url);
    request.setTransferTimeout(10000);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::SameOriginRedirectPolicy);
    request.setRawHeader("User-Agent", "Vexa");
    pending_ = true;
    auto* reply = network_.get(request);
    QTimer::singleShot(10000, reply, &QNetworkReply::abort);
    connect(reply, &QNetworkReply::readyRead, this, [reply] {
        if (reply->bytesAvailable() > responseLimit) reply->abort();
    });
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        pending_ = false;
        reply->deleteLater();
        try {
            if (reply->error() != QNetworkReply::NoError
                || reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() != 200) {
                throw std::runtime_error(reply->errorString().toStdString());
            }
            const auto data = reply->readAll();
            emit received(parse(data));
        } catch (const std::exception& error) {
            emit failed(QString::fromUtf8(error.what()));
        }
    });
}

core::model::ExchangeRates CbrCurrencyClient::parse(const QByteArray& xml)
{
    if (xml.size() > responseLimit || xml.contains("<!DOCTYPE")) {
        throw std::runtime_error("Invalid CBR document");
    }
    // Нужные поля ЦБ (код, номинал, цена, дата) содержат только ASCII.
    // Читаем их независимо от поддержки windows-1251 конкретной сборкой Qt.
    QXmlStreamReader reader(QString::fromLatin1(xml));
    if (!reader.readNextStartElement() || reader.name() != QLatin1String("ValCurs")) {
        throw std::runtime_error("Invalid CBR root element");
    }
    const auto date = QDate::fromString(reader.attributes().value(QLatin1String("Date")).toString(),
                                      QStringLiteral("dd.MM.yyyy"));
    core::model::ExchangeRates::Quotes quotes;
    while (reader.readNextStartElement()) {
        if (reader.name() != QLatin1String("Valute")) {
            reader.skipCurrentElement();
            continue;
        }
        QString code, nominal, value;
        while (reader.readNextStartElement()) {
            const auto name = reader.name().toString();
            if (name == QLatin1String("CharCode")) code = reader.readElementText();
            else if (name == QLatin1String("Nominal")) nominal = reader.readElementText();
            else if (name == QLatin1String("Value")) value = reader.readElementText();
            else reader.skipCurrentElement();
        }
        if (code != QLatin1String("USD") && code != QLatin1String("EUR")
            && code != QLatin1String("CNY")) continue;
        bool valid = false;
        const auto count = nominal.toLongLong(&valid);
        if (!valid || count <= 0 || count > 1000000
            || !quotes.emplace(code.toStdString(), core::model::ExchangeRates::Quote{
                price(value), count}).second) {
            throw std::runtime_error("Invalid or duplicate CBR quote");
        }
    }
    while (!reader.atEnd()) reader.readNext();
    if (reader.hasError()) throw std::runtime_error(reader.errorString().toStdString());
    return core::model::ExchangeRates(date, std::move(quotes));
}

} // namespace api
