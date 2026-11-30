#include "BybitCredentialsStore.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QLockFile>
#include <QSaveFile>
#include <QStandardPaths>

#include <stdexcept>

namespace services {

BybitCredentialsStore::BybitCredentialsStore(const QString& filePath)
{
    if (!filePath.isEmpty()) {
        filePath_ = filePath;
        return;
    }

#if defined(Q_OS_ANDROID) || defined(Q_OS_IOS)
    const auto directory = QStandardPaths::writableLocation(
        QStandardPaths::AppDataLocation
    );
#else
    const auto directory = QCoreApplication::applicationDirPath();
#endif

    if (directory.isEmpty() || !QDir{}.mkpath(directory)) {
        throw std::runtime_error(
            "Не удалось создать каталог для bybit.json"
        );
    }

    filePath_ = QDir(directory).filePath(
        QStringLiteral("bybit.json")
    );
}

QHash<QUuid, BybitCredentials> BybitCredentialsStore::load() const
{
    QFile file{filePath_};

    if (!file.exists()) {
        return {};
    }

    if (!file.open(QIODevice::ReadOnly)) {
        throw std::runtime_error(
            QStringLiteral("Не удалось открыть bybit.json: %1")
                .arg(file.errorString())
                .toStdString()
        );
    }

    constexpr qint64 maximumSize = 1024 * 1024;
    const auto data = file.read(maximumSize + 1);

    if (file.error() != QFileDevice::NoError) {
        throw std::runtime_error("Не удалось прочитать bybit.json");
    }

    if (data.size() > maximumSize) {
        throw std::runtime_error("Файл bybit.json слишком большой");
    }

    QJsonParseError error;
    const auto document = QJsonDocument::fromJson(data, &error);

    if (error.error != QJsonParseError::NoError
        || !document.isObject()) {
        throw std::runtime_error("Некорректный JSON в bybit.json");
    }

    const auto root = document.object();

    if (root.value(QStringLiteral("version")).toInt(-1) != 1
        || !root.value(QStringLiteral("accounts")).isObject()) {
        throw std::runtime_error("Неизвестный формат bybit.json");
    }

    const auto accounts = root.value(
        QStringLiteral("accounts")
    ).toObject();

    QHash<QUuid, BybitCredentials> result;

    for (auto it = accounts.begin(); it != accounts.end(); ++it) {
        const QUuid id{it.key()};
        const auto object = it.value().toObject();

        BybitCredentials credentials{
            object.value(QStringLiteral("apiKey")).toString().trimmed(),
            object.value(QStringLiteral("apiSecret")).toString().trimmed()
        };

        if (id.isNull()
            || result.contains(id)
            || credentials.apiKey.isEmpty()
            || credentials.apiSecret.isEmpty()) {
            throw std::runtime_error(
                "Некорректная запись счёта в bybit.json"
            );
        }

        result.insert(id, credentials);
    }

    return result;
}

void BybitCredentialsStore::save(
    const QUuid& accountId,
    const BybitCredentials& credentials) const
{
    const BybitCredentials normalized{
        credentials.apiKey.trimmed(),
        credentials.apiSecret.trimmed()
    };

    if (accountId.isNull()
        || normalized.apiKey.isEmpty()
        || normalized.apiSecret.isEmpty()) {
        throw std::invalid_argument("Не указан счёт, ключ или секрет");
    }

    QLockFile lock{filePath_ + QStringLiteral(".lock")};

    if (!lock.tryLock(1000)) {
        throw std::runtime_error("Файл bybit.json занят другим процессом");
    }

    auto stored = load();
    stored.insert(accountId, normalized);

    QJsonObject accounts;

    for (auto it = stored.cbegin(); it != stored.cend(); ++it) {
        accounts.insert(
            it.key().toString(QUuid::WithoutBraces),
            QJsonObject{
                {QStringLiteral("apiKey"), it->apiKey},
                {QStringLiteral("apiSecret"), it->apiSecret}
            }
        );
    }

    const QJsonObject root{
        {QStringLiteral("version"), 1},
        {QStringLiteral("accounts"), accounts}
    };

    const auto data = QJsonDocument(root).toJson(
        QJsonDocument::Indented
    );

    QSaveFile file{filePath_};

    if (!file.open(QIODevice::WriteOnly)) {
        throw std::runtime_error(
            QStringLiteral("Не удалось записать bybit.json: %1")
                .arg(file.errorString())
                .toStdString()
        );
    }

    if (file.write(data) != data.size() || !file.commit()) {
        throw std::runtime_error("Не удалось сохранить bybit.json");
    }
}

} // namespace services