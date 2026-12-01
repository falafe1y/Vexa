#include "AndroidUi.h"
#include "LedgerInterface.h"
#include "UpdateInterface.h"
#include "EconomicIndicatorsInterface.h"
#include "BybitInterface.h"

#include <QAbstractItemModel>
#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QMetaProperty>
#include <QPointer>
#include <stdexcept>

#ifdef Q_OS_ANDROID
#include <QJniEnvironment>
#include <QJniObject>
#endif

namespace mobile {
namespace {
#ifdef Q_OS_ANDROID
QPointer<AndroidUi> instance;
void receive(JNIEnv* env, jclass, jstring input)
{
    const QString json = QJniObject::fromLocalRef(env->NewLocalRef(input)).toString();
    QMetaObject::invokeMethod(qApp, [json] {
        if (instance) instance->dispatch(QJsonDocument::fromJson(json.toUtf8()).object());
    }, Qt::QueuedConnection);
}
#endif
QJsonArray rows(QAbstractItemModel& model)
{
    QJsonArray result;
    const auto roles = model.roleNames();
    for (int row = 0; row < model.rowCount(); ++row) {
        QJsonObject item;
        const auto index = model.index(row, 0);
        for (auto it = roles.cbegin(); it != roles.cend(); ++it)
            item.insert(QString::fromUtf8(it.value()), QJsonValue::fromVariant(model.data(index, it.key())));
        result.append(item);
    }
    return result;
}
}

AndroidUi::AndroidUi(interfaces::LedgerInterface& ledger, interfaces::UpdateInterface& updates,
                     interfaces::EconomicIndicatorsInterface& economic,
                     interfaces::BybitInterface& bybit, QObject* parent)
    : QObject(parent), ledger_(ledger), updates_(updates), economic_(economic), bybit_(bybit)
{
    timer_.setSingleShot(true);
    connect(&timer_, &QTimer::timeout, this, &AndroidUi::flush);
    watch(ledger_);
    watch(updates_);
    watch(economic_);
    watch(bybit_);
    connect(&ledger_, &interfaces::LedgerInterface::historyFilterChanged, this, [this] {
        ++historyRevision_;
        invalidate();
    });
    connect(&ledger_, &interfaces::LedgerInterface::errorOccurred, this, [this](const QString& error) {
        if (!bybitCommand_) reply(false, error);
    });
    connect(&ledger_, &interfaces::LedgerInterface::commandFinished, this, [this] {
        if (!bybitCommand_) reply(true);
    });
    connect(&bybit_, &interfaces::BybitInterface::errorOccurred, this, [this](const QString& error) {
        if (bybitCommand_ && !bybit_.isBusy()) reply(false, error);
    });
    connect(&bybit_, &interfaces::BybitInterface::commandFinished, this, [this](const QString& command) {
        if (bybitCommand_ && (command == QLatin1String("createBybitAccount")
            || command == QLatin1String("renameBybitAccount"))) reply(true);
    });
}
AndroidUi::~AndroidUi()
{
#ifdef Q_OS_ANDROID
    if (instance == this) instance.clear();
#endif
}
void AndroidUi::watch(QObject& object)
{
    const auto* meta = object.metaObject();
    const auto slot = metaObject()->method(metaObject()->indexOfSlot("invalidate()"));
    for (int i = QObject::staticMetaObject.propertyCount(); i < meta->propertyCount(); ++i) {
        const auto property = meta->property(i);
        if (property.hasNotifySignal()) connect(&object, property.notifySignal(), this, slot, Qt::UniqueConnection);
        if (auto* model = qvariant_cast<QAbstractItemModel*>(property.read(&object))) {
            const auto key = QString::fromLatin1(property.name());
            dirtyModels_.insert(key);
            const auto changed = [this, key] { dirtyModels_.insert(key); invalidate(); };
            connect(model, &QAbstractItemModel::dataChanged, this, changed);
            connect(model, &QAbstractItemModel::rowsInserted, this, changed);
            connect(model, &QAbstractItemModel::rowsRemoved, this, changed);
            connect(model, &QAbstractItemModel::rowsMoved, this, changed);
            connect(model, &QAbstractItemModel::modelReset, this, changed);
            connect(model, &QAbstractItemModel::layoutChanged, this, changed);
        }
    }
}
void AndroidUi::invalidate() { timer_.start(0); }
QJsonObject AndroidUi::snapshot()
{
    const auto append = [this](QObject& object) {
        const auto* meta = object.metaObject();
        for (int i = QObject::staticMetaObject.propertyCount(); i < meta->propertyCount(); ++i) {
            const auto prop = meta->property(i);
            const auto key = QString::fromLatin1(prop.name());
            const auto value = prop.read(&object);
            if (auto* model = qvariant_cast<QAbstractItemModel*>(value)) {
                if (key == QLatin1String("historyModel") && ledger_.isHistoryLoading() && cache_.contains(key)) continue;
                if (dirtyModels_.remove(key) || !cache_.contains(key)) cache_[key] = rows(*model);
            } else if (key != QLatin1String("historyDays") || !ledger_.isHistoryLoading() || !cache_.contains(key)) {
                cache_[key] = QJsonValue::fromVariant(value);
            }
        }
    };
    append(ledger_);
    append(updates_);
    append(economic_);
    cache_["bybitReady"] = bybit_.isReady();
    cache_["bybitBusy"] = bybit_.isBusy();
    QJsonObject defaults, recipients;
    for (int payout = 0; payout < 5; ++payout)
        for (int term = 0; term < 7; ++term)
            defaults[QString::number(payout) + QLatin1Char(':') + QString::number(term)]
                = QJsonObject::fromVariantMap(ledger_.depositDefaults(payout, term));
    for (const auto& code : ledger_.currencyCodes())
        recipients[code] = QJsonArray::fromVariantList(ledger_.depositRecipients(code));
    cache_["depositDefaults"] = defaults;
    cache_["depositRecipients"] = recipients;
    cache_["today"] = ledger_.currentDateText();
    cache_["savingsToday"] = ledger_.savingsTodayText();
    cache_["savingsPaymentDay"] = ledger_.savingsPaymentDay();
    cache_["suggestedAccountId"] = ledger_.suggestedAccountId();
    cache_["historyRevision"] = historyRevision_;
    return cache_;
}
void AndroidUi::flush()
{
    const auto state = snapshot();
    QJsonObject changes;
    for (auto it = state.begin(); it != state.end(); ++it)
        if (!sent_.contains(it.key()) || sent_.value(it.key()) != it.value()) changes[it.key()] = it.value();
    QJsonObject message;
    if (changes.contains("historyModel") && sent_.contains("historyModel")
        && sent_.value("historyRevision") == state.value("historyRevision")) {
        const auto previous = sent_.value("historyModel").toArray();
        const auto current = state.value("historyModel").toArray();
        bool appended = !previous.isEmpty() && current.size() > previous.size();
        for (qsizetype i = 0; appended && i < previous.size(); ++i)
            appended = previous.at(i) == current.at(i);
        if (appended) {
            QJsonArray items;
            for (qsizetype i = previous.size(); i < current.size(); ++i) items.append(current.at(i));
            message["historyAppend"] = QJsonObject{{"count", previous.size()},
                {"revision", historyRevision_}, {"items", items}};
            changes.remove("historyModel");
        }
    }
    sent_ = state;
    if (!changes.isEmpty()) message["state"] = changes;
    if (!message.isEmpty()) emit messageReady(message);
}
void AndroidUi::reply(bool success, const QString& error)
{
    emit messageReady({{"result", QJsonObject{{"request", request_}, {"success", success}, {"error", error}}}});
    request_ = 0;
    bybitCommand_ = false;
    invalidate();
}
void AndroidUi::start()
{
#ifdef Q_OS_ANDROID
    instance = this;
    QJniEnvironment env;
    const JNINativeMethod methods[] = {{const_cast<char*>("command"), const_cast<char*>("(Ljava/lang/String;)V"), reinterpret_cast<void*>(receive)}};
    if (!env.registerNativeMethods("com/vexa/mobile/NativeApp", methods, 1))
        throw std::runtime_error("Не удалось подключить Android-интерфейс");
    connect(this, &AndroidUi::messageReady, this, [](const QJsonObject& message) {
        QJniObject::callStaticMethod<void>("com/vexa/mobile/NativeApp", "update", "(Ljava/lang/String;)V",
            QJniObject::fromString(QString::fromUtf8(QJsonDocument(message).toJson(QJsonDocument::Compact))).object<jstring>());
    });
    QNativeInterface::QAndroidApplication::runOnAndroidMainThread([] {
        const QJniObject context = QNativeInterface::QAndroidApplication::context();
        QJniObject::callStaticMethod<void>("com/vexa/mobile/NativeApp", "start", "(Landroid/content/Context;)V", context.object());
        QNativeInterface::QAndroidApplication::hideSplashScreen();
    });
#endif
    invalidate();
}
void AndroidUi::dispatch(const QJsonObject& data)
{
    const auto cmd = data.value("command").toString();
    const auto s = [&data](const char* key) { return data.value(QLatin1String(key)).toString(); };
    const auto n = [&data](const char* key) { return data.value(QLatin1String(key)).toInt(); };
    if (cmd == QLatin1String("snapshot")) { sent_ = {}; invalidate(); return; }
    if (cmd == QLatin1String("account")) { ledger_.setHistoryAccountId(s("id")); return; }
    if (cmd == QLatin1String("asset")) { ledger_.setSelectedAsset(n("value")); return; }
    if (cmd == QLatin1String("search")) { ledger_.setHistorySearchText(s("text")); return; }
    if (cmd == QLatin1String("type")) { ledger_.setHistoryOperationType(n("value")); return; }
    if (cmd == QLatin1String("history")) { ledger_.filterHistory(s("accountId"), s("categoryId")); return; }
    if (cmd == QLatin1String("resetHistory")) { ledger_.resetHistoryFilters(); return; }
    if (cmd == QLatin1String("more")) {
        if (data.value("revision").toInteger() == historyRevision_ && n("count") == ledger_.historyModel()->rowCount()
            && !ledger_.isHistoryLoading() && ledger_.historyHasMore()) ledger_.loadMoreHistory();
        return;
    }
    if (cmd == QLatin1String("release")) { updates_.openReleasePage(); return; }
    if (cmd == QLatin1String("checkUpdates")) { updates_.checkForUpdates(); return; }
    if (request_ || ledger_.isCommandPending() || bybit_.isBusy()) {
        const auto incomingRequest = data.value("request").toInteger();
        if (incomingRequest) {
            emit messageReady({{"result", QJsonObject{{"request", incomingRequest}, {"success", false},
                {"error", QStringLiteral("Дождитесь завершения команды")}}}});
        }
        return;
    }
    request_ = data.value("request").toInteger();
    if (cmd == QLatin1String("createBybitAccount")) {
        bybitCommand_ = true;
        bybit_.createAccount(s("name"), s("apiKey"), s("apiSecret"));
        return;
    }
    if (cmd == QLatin1String("updateBybitAccount")) {
        bybitCommand_ = true;
        bybit_.updateAccount(s("id"), s("name"), s("apiKey"), s("apiSecret"));
        return;
    }
    if (cmd == QLatin1String("baseCurrency")) { const bool ok = ledger_.setBaseCurrencyCode(s("currency")); if (request_) reply(ok); }
    else if (cmd == QLatin1String("createAccount")) ledger_.createAccount(s("name"), n("type"), s("currency"), s("amount"), s("limit"), data.value("includeDebt").toBool(true));
    else if (cmd == QLatin1String("updateAccount")) ledger_.updateAccount(s("id"), s("name"), n("type"), s("currency"), s("amount"), s("limit"), data.value("includeDebt").toBool(true));
    else if (cmd == QLatin1String("createDepositAccount")) ledger_.createDepositAccount(s("name"), s("currency"), s("amount"), s("rate"), n("payout"), data.value("replenish").toBool(), data.value("withdraw").toBool(), data.value("capitalize").toBool(), s("recipient"), s("first"), n("term"), s("maturity"));
    else if (cmd == QLatin1String("updateDepositAccount")) ledger_.updateDepositAccount(s("id"), s("name"), s("rate"));
    else if (cmd == QLatin1String("createSavingsAccount")) ledger_.createSavingsAccount(s("name"), s("currency"), s("amount"), s("rate"), n("payout"), n("basis"), s("date"), n("day"));
    else if (cmd == QLatin1String("updateSavingsAccount")) ledger_.updateSavingsAccount(s("id"), s("name"), s("currency"), s("amount"), s("rate"), n("payout"), n("basis"), s("date"), n("day"));
    else if (cmd == QLatin1String("createCategory")) ledger_.createCategory(s("name"), n("type"));
    else if (cmd == QLatin1String("updateCategory")) ledger_.updateCategory(s("id"), s("name"), n("type"));
    else if (cmd == QLatin1String("updateOperation")) ledger_.updateOperation(s("id"), n("type"), s("accountId"), s("secondaryId"), s("amount"), s("date"), s("description"));
    else if (cmd == QLatin1String("income")) ledger_.addIncome(s("accountId"), s("secondaryId"), s("amount"), s("date"), s("description"));
    else if (cmd == QLatin1String("expense")) ledger_.addExpense(s("accountId"), s("secondaryId"), s("amount"), s("date"), s("description"));
    else if (cmd == QLatin1String("transfer")) ledger_.transfer(s("accountId"), s("secondaryId"), s("amount"), s("date"), s("description"));
    else if (cmd == QLatin1String("removeAccount")) ledger_.removeAccount(s("id"));
    else if (cmd == QLatin1String("removeCategory")) ledger_.removeCategory(s("id"));
    else if (cmd == QLatin1String("removeOperation")) ledger_.removeOperation(s("id"));
    else reply(false, QStringLiteral("Неизвестное действие"));
}
}
