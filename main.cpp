#include "LedgerInterface.h"
#include "LedgerService.h"

#include "SettingsService.h"

#include "UpdateService.h"
#include "UpdateInterface.h"

#include "ExchangeRateService.h"
#include "EconomicIndicatorsService.h"
#include "EconomicIndicatorsInterface.h"

#include "SavingsClock.h"

#include "BybitSyncService.h"
#include "BybitCredentialsStore.h"
#include "BybitInterface.h"

#include <QDebug>
#include <QDir>
#include <QGuiApplication>
#include <QFontDatabase>
#include <QIcon>
#ifdef Q_OS_ANDROID
#include "ui/android/AndroidUi.h"
#endif
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QStandardPaths>
#include <QVariant>

#ifdef VEXA_AUTO_TABLET_UI
#include <QScreen>

#include <algorithm>
#endif

#include <exception>
#include <memory>

int main(int argc, char* argv[])
{
    QGuiApplication app(argc, argv);
    // QCoreApplication::setOrganizationName(QStringLiteral("Vexa"));
    QCoreApplication::setApplicationName(QStringLiteral("Vexa"));
    QCoreApplication::setApplicationVersion(QStringLiteral(VEXA_VERSION));
#if !defined(Q_OS_ANDROID) && !defined(Q_OS_IOS)
    QGuiApplication::setWindowIcon(QIcon(QStringLiteral(":/icons/vexa.png")));
#endif
#if defined(Q_OS_LINUX) && !defined(Q_OS_ANDROID)
    QGuiApplication::setDesktopFileName(QStringLiteral("vexa"));
#endif

    // Presentation-only fonts; no legacy services, controllers or JS.
    const QDir editorialFonts(QStringLiteral(":/fonts/editorial"));
    for (const QString& name : editorialFonts.entryList(
             {QStringLiteral("*.ttf")}, QDir::Files)) {
        if (QFontDatabase::addApplicationFont(editorialFonts.filePath(name)) < 0) {
            qCritical() << "Не удалось загрузить шрифт:" << name;
            return 1;
        }
    }

    try {
        const auto directory = QStandardPaths::writableLocation(
            QStandardPaths::AppDataLocation);

        if (directory.isEmpty() || !QDir{}.mkpath(directory)) {
            qCritical() << "Не удалось создать каталог данных";
            return 1;
        }

        const auto filePath = QDir{directory}.filePath(QStringLiteral("vexa.sqlite3"));

        services::LedgerService service;
        services::BybitCredentialsStore bybitCredentials;
        services::BybitSyncService bybitSync{service, bybitCredentials};

        // ВРЕМЕННО
        QObject::connect(
            &service,
            &services::LedgerService::loaded,
            &app,
            [](qint64 accounts, qint64 categories, qint64 operations) {
                qDebug() << "БД успешно загружена:"
                         << accounts << "счетов,"
                         << categories << "категорий,"
                         << operations << "операций";
            }
        );

        QObject::connect(
            &service,
            &services::LedgerService::failed,
            &app,
            [](const QString& message) {
                qCritical() << "Ошибка открытия БД:" << message;
            }
        );

        services::ExchangeRateService exchangeRates{service};
        services::SavingsClock savingsClock{service};
        services::SettingsService settings;
        interfaces::LedgerInterface ledgerInterface{service, settings};
        interfaces::BybitInterface bybitInterface{service, bybitSync, bybitCredentials};
        services::UpdateService updateService;
        interfaces::UpdateInterface updateInterface{updateService};
        services::EconomicIndicatorsService economicService;
        interfaces::EconomicIndicatorsInterface economicInterface{economicService};

#ifdef Q_OS_ANDROID
        std::unique_ptr<mobile::AndroidUi> androidUi;
        bool nativePhone = true;
#ifdef VEXA_AUTO_TABLET_UI
        if (const auto* screen = QGuiApplication::primaryScreen()) {
            const auto size = screen->size();
            nativePhone = std::min(size.width(), size.height()) < 600;
        }
#endif
#ifdef VEXA_NATIVE_FORCE_TABLET
        nativePhone = false;
#endif
        if (nativePhone) {
            androidUi = std::make_unique<mobile::AndroidUi>(ledgerInterface, updateInterface, economicInterface, bybitInterface);
            androidUi->start();
        }
#endif
        std::unique_ptr<QQmlApplicationEngine> engine;
        const auto loadQml = [&] {
            engine = std::make_unique<QQmlApplicationEngine>();
            auto& qml = *engine;
            QObject::connect(&qml, &QQmlApplicationEngine::objectCreationFailed,
                &app, [] { QCoreApplication::exit(-1); }, Qt::QueuedConnection);

            qml.rootContext()->setContextProperty(
                QStringLiteral("appVersion"),
                QCoreApplication::applicationVersion()
            );
            qml.rootContext()->setContextProperty(
                QStringLiteral("economicIndicators"), &economicInterface);

            qml.rootContext()->setContextProperty(
                QStringLiteral("bybit"),
                &bybitInterface
            );

            qml.setInitialProperties({
                {QStringLiteral("ledger"),
                 QVariant::fromValue(static_cast<QObject*>(&ledgerInterface))},
                {QStringLiteral("updates"),
                 QVariant::fromValue(static_cast<QObject*>(&updateInterface))}
            });
            QString entryType = QStringLiteral(VEXA_UI_ENTRY_TYPE);
#ifdef VEXA_AUTO_TABLET_UI
            if (const auto* screen = QGuiApplication::primaryScreen()) {
                const auto size = screen->size();
                constexpr int tabletMinimumSide = 600;
                if (std::min(size.width(), size.height()) >= tabletMinimumSide)
                    entryType = QStringLiteral("TabletMainView");
            }
#endif
            qml.loadFromModule("UI", entryType);

            return !qml.rootObjects().isEmpty();
        };
#ifdef Q_OS_ANDROID
        if (!nativePhone && !loadQml()) return 1;
#else
        if (!loadQml()) return 1;
#endif

        qDebug() << "Файл БД:" << filePath;
        service.open(filePath);
        updateService.checkForUpdates();
        economicService.check();
        return app.exec();
    } catch (const std::exception& error) {
        qCritical() << "Ошибка запуска:" << error.what();
        return 1;
    }
}
