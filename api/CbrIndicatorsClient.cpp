#include "CbrIndicatorsClient.h"

#include <QNetworkReply>
#include <QRegularExpression>
#include <QTimer>
#include <QXmlStreamReader>

#include <stdexcept>

namespace api {
namespace {
constexpr qint64 responseLimit = 1024 * 1024;

int percent(const QString& text)
{
    static const QRegularExpression format(QStringLiteral("^(-?)([0-9]{1,3})(?:\\.([0-9]{1,2}))?$"));
    const auto match = format.match(text.trimmed());
    if (!match.hasMatch()) throw std::runtime_error("Invalid CBR percentage");
    const auto value = match.captured(2).toInt() * 100
        + match.captured(3).leftJustified(2, QLatin1Char('0')).toInt();
    return match.captured(1).isEmpty() ? value : -value;
}
} // namespace

CbrIndicatorsClient::CbrIndicatorsClient(QObject* parent) : QObject(parent), network_(this) {}

void CbrIndicatorsClient::request(QDate today)
{
    if (!today.isValid()) return;
    fetch(Kind::KeyRate, today);
    fetch(Kind::Inflation, today);
}

void CbrIndicatorsClient::fetch(Kind kind, QDate today)
{
    auto& pending = kind == Kind::KeyRate ? keyRatePending_ : inflationPending_;
    if (pending) return;
    const bool rate = kind == Kind::KeyRate;
    const auto method = rate ? QStringLiteral("KeyRateXML") : QStringLiteral("InflationXML");
    const auto endpoint = rate
        ? QStringLiteral("https://www.cbr.ru/DailyInfoWebServ/DailyInfo.asmx")
        : QStringLiteral("https://www.cbr.ru/secinfo/secinfo.asmx");
    // Запас по датам покрывает выходные и задержки месячной статистики.
    const auto from = rate ? today.addDays(-31) : today.addYears(-1);
    const auto fromTag = rate ? QStringLiteral("fromDate") : QStringLiteral("DateFrom");
    const auto toTag = rate ? QStringLiteral("ToDate") : QStringLiteral("DateTo");
    const auto body = QStringLiteral(
        "<?xml version=\"1.0\" encoding=\"utf-8\"?>"
        "<soap:Envelope xmlns:soap=\"http://schemas.xmlsoap.org/soap/envelope/\">"
        "<soap:Body><%1 xmlns=\"http://web.cbr.ru/\">"
        "<%2>%3T00:00:00</%2><%4>%5T23:59:59</%4>"
        "</%1></soap:Body></soap:Envelope>")
        .arg(method, fromTag, from.toString(Qt::ISODate), toTag, today.toString(Qt::ISODate)).toUtf8();
    QNetworkRequest request{QUrl(endpoint)};
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("text/xml; charset=utf-8"));
    request.setRawHeader("SOAPAction", QByteArray("\"http://web.cbr.ru/") + method.toUtf8() + '"');
    request.setRawHeader("User-Agent", "Vexa");
    request.setTransferTimeout(10000);
    // Перенаправление POST может изменить метод запроса. Используем точные адреса ЦБ.
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    pending = true;
    auto* reply = network_.post(request, body);
    QTimer::singleShot(10000, reply, &QNetworkReply::abort);
    connect(reply, &QNetworkReply::readyRead, this, [reply] {
        if (reply->bytesAvailable() > responseLimit) reply->abort();
    });
    connect(reply, &QNetworkReply::finished, this, [this, reply, kind, today] {
        (kind == Kind::KeyRate ? keyRatePending_ : inflationPending_) = false;
        reply->deleteLater();
        try {
            if (reply->error() != QNetworkReply::NoError
                || reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() != 200)
                throw std::runtime_error(reply->errorString().toStdString());
            const auto value = parse(reply->readAll(), kind, today);
            if (kind == Kind::KeyRate) emit keyRateReceived(value.date, value.hundredths);
            else emit inflationReceived(value.date, value.hundredths);
        } catch (const std::exception& error) {
            emit failed(QStringLiteral("%1: %2")
                .arg(kind == Kind::KeyRate ? QStringLiteral("Ключевая ставка") : QStringLiteral("Инфляция"),
                     QString::fromUtf8(error.what())));
        }
    });
}

core::model::EconomicIndicator CbrIndicatorsClient::parse(
    const QByteArray& xml, Kind kind, QDate today)
{
    if (!today.isValid() || xml.size() > responseLimit || xml.contains("<!DOCTYPE"))
        throw std::runtime_error("Invalid CBR document");
    QXmlStreamReader reader(xml);
    const bool rate = kind == Kind::KeyRate;
    const auto resultName = rate ? QStringLiteral("KeyRateXMLResult") : QStringLiteral("InflationXMLResult");
    const auto rootName = rate ? QStringLiteral("KeyRate") : QStringLiteral("Infl");
    const auto rowName = rate ? QStringLiteral("KR") : QStringLiteral("RI");
    core::model::EconomicIndicator latest;
    bool foundResult = false, foundRoot = false;
    while (!reader.atEnd()) {
        reader.readNext();
        if (!reader.isStartElement()) continue;
        if (reader.name() == resultName) {
            foundResult = true;
            while (reader.readNextStartElement()) {
                if (reader.name() != rootName) { reader.skipCurrentElement(); continue; }
                foundRoot = true;
                while (reader.readNextStartElement()) {
                    if (reader.name() != rowName) { reader.skipCurrentElement(); continue; }
                    QString dateText, valueText;
                    while (reader.readNextStartElement()) {
                        if (reader.name() == (rate ? QLatin1String("DT") : QLatin1String("DTS")))
                            dateText = reader.readElementText();
                        else if (reader.name() == (rate ? QLatin1String("Rate") : QLatin1String("infVal")))
                            valueText = reader.readElementText();
                        else reader.skipCurrentElement();
                    }
                    const auto date = rate ? QDate::fromString(dateText.left(10), Qt::ISODate)
                        : QDate::fromString(QStringLiteral("01.") + dateText, QStringLiteral("dd.MM.yyyy"));
                    if (!date.isValid()) throw std::runtime_error("Invalid CBR date");
                    const auto value = percent(valueText);
                    if ((rate && value < 0) || (!rate && value < -10000))
                        throw std::runtime_error("Invalid CBR percentage range");
                    if (date <= today && (!latest.isValid() || date > latest.date))
                        latest = {date, value};
                }
            }
        }
    }
    if (reader.hasError() || !foundResult || !foundRoot || !latest.isValid())
        throw std::runtime_error("Missing or invalid CBR indicator");
    return latest;
}

} // namespace api
