#pragma once

#include <QHash>
#include <QString>
#include <QUuid>

namespace services {

struct BybitCredentials
{
    QString apiKey;
    QString apiSecret;
};

class BybitCredentialsStore final
{
public:
    explicit BybitCredentialsStore(const QString& filePath = {});

    QHash<QUuid, BybitCredentials> load() const;

    void save(
        const QUuid& accountId,
        const BybitCredentials& credentials
        ) const;

private:
    QString filePath_;
};

} // namespace services