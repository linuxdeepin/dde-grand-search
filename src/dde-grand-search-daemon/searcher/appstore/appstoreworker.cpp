// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "appstoreworker.h"
#include "appstoreheaderprovider.h"
#include "appstorepackagecache.h"
#include "global/builtinsearch.h"

#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QLoggingCategory>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSet>
#include <QTimer>
#include <QUrl>

Q_DECLARE_LOGGING_CATEGORY(logDaemon)

using namespace GrandSearch;

namespace {
constexpr char kSearchUrlTemplate[] = "https://appstore.uniontech.com/store-dist-operaton/getTabDetail/searchApp/%1?req_page_num=1&max_results=6";
constexpr int kDebounceMs = 300;
constexpr int kRequestTimeoutMs = 2500;
constexpr int kMaxShowCount = 3;
constexpr char kAppMimeType[] = "application/x-appstore-app";
constexpr char kSearchMimeType[] = "application/x-appstore-search";
}

AppStoreWorker::AppStoreWorker(const QString &name, AppStorePackageCache *cache,
                               AppStoreHeaderProvider *headerProvider, QObject *parent)
    : ProxyWorker(name, parent),
      m_cache(cache),
      m_headerProvider(headerProvider)
{
    m_nam = new QNetworkAccessManager(this);
    m_debounceTimer = new QTimer(this);
    m_debounceTimer->setSingleShot(true);
    m_debounceTimer->setInterval(kDebounceMs);
    connect(m_debounceTimer, &QTimer::timeout, this, &AppStoreWorker::onDebounceTimeout);

    m_timeoutTimer = new QTimer(this);
    m_timeoutTimer->setSingleShot(true);
    m_timeoutTimer->setInterval(kRequestTimeoutMs);
    connect(m_timeoutTimer, &QTimer::timeout, this, &AppStoreWorker::onTimeout);
}

AppStoreWorker::~AppStoreWorker()
{
    if (m_debounceTimer)
        m_debounceTimer->stop();
    if (m_timeoutTimer)
        m_timeoutTimer->stop();
    disconnectCache();
    cleanupReply();
}

bool AppStoreWorker::parseSearchContext(const QString &context, QStringList &keywords)
{
    QJsonParseError error;
    QJsonDocument doc = QJsonDocument::fromJson(context.toUtf8(), &error);
    if (error.error == QJsonParseError::NoError && doc.isObject()) {
        const QJsonArray arr = doc.object().value("Keyword").toArray();
        for (const QJsonValue &value : arr) {
            const QString key = value.toString().trimmed();
            if (!key.isEmpty())
                keywords.append(key);
        }
        if (!keywords.isEmpty())
            return true;
    }

    const QString keyword = context.trimmed();
    if (!keyword.isEmpty())
        keywords.append(keyword);
    return !keywords.isEmpty();
}

bool AppStoreWorker::isValidKeyword(const QString &keyword)
{
    const QString text = keyword.trimmed();
    if (text.isEmpty())
        return false;

    if (text.startsWith('/')
            || text.startsWith("~/")
            || text.startsWith("~\\")
            || text.startsWith("file://", Qt::CaseInsensitive)
            || text.startsWith("smb://", Qt::CaseInsensitive)) {
        return false;
    }

    if (text.size() == 1)
        return text.at(0).script() == QChar::Script_Han;

    return true;
}

void AppStoreWorker::setContext(const QString &context)
{
    m_keywords.clear();
    if (parseSearchContext(context, m_keywords))
        m_keyword = m_keywords.join(' ');
    else
        m_keyword.clear();
}

bool AppStoreWorker::isAsync() const
{
    return true;
}

bool AppStoreWorker::working(void *context)
{
    if (!m_status.testAndSetRelease(Ready, Runing))
        return false;

    // 无效关键字直接视为未启动，避免异步结束信号早于 TaskCommander 建立连接
    if (!isValidKeyword(m_keyword)) {
        qCDebug(logDaemon) << "App store search keyword filtered - Length:" << m_keyword.size();
        m_status.storeRelease(Completed);
        return false;
    }

    const QString taskID = context ? *static_cast<QString *>(context) : QString();
    QMetaObject::invokeMethod(this, [this, taskID]() { onStart(taskID); }, Qt::QueuedConnection);
    return true;
}

void AppStoreWorker::onStart(const QString &taskID)
{
    if (m_status.loadAcquire() != Runing)
        return;

    m_taskID = taskID;
    if (!isValidKeyword(m_keyword)) {
        qCDebug(logDaemon) << "App store search keyword filtered - Length:" << m_keyword.size();
        finish();
        return;
    }

    qCDebug(logDaemon) << "App store search scheduled - Keyword length:" << m_keyword.size()
                       << "Task ID:" << m_taskID;
    m_debounceTimer->start();
}

void AppStoreWorker::onDebounceTimeout()
{
    if (m_status.loadAcquire() != Runing)
        return;

    m_timeoutTimer->start();

    if (m_cache && m_cache->isReady()) {
        sendRequest();
        return;
    }

    if (!m_cache) {
        finish();
        return;
    }

    m_waitingCache = true;
    connect(m_cache, &AppStorePackageCache::ready, this, &AppStoreWorker::onCacheReady, Qt::UniqueConnection);
    connect(m_cache, &AppStorePackageCache::failed, this, &AppStoreWorker::onCacheFailed, Qt::UniqueConnection);
    m_cache->ensureLoaded();
}

void AppStoreWorker::onCacheReady()
{
    if (!m_waitingCache || m_status.loadAcquire() != Runing)
        return;

    disconnectCache();
    m_waitingCache = false;
    sendRequest();
}

void AppStoreWorker::onCacheFailed()
{
    if (!m_waitingCache)
        return;

    disconnectCache();
    m_waitingCache = false;
    qCWarning(logDaemon) << "Local package cache unavailable, hide app store group";
    finish();
}

void AppStoreWorker::sendRequest()
{
    if (m_status.loadAcquire() != Runing || m_reply)
        return;

    const QString encodedKeyword = QString::fromLatin1(QUrl::toPercentEncoding(m_keyword));
    const QString urlString = QString::fromLatin1(kSearchUrlTemplate).arg(encodedKeyword);
    const QUrl url = QUrl::fromEncoded(urlString.toUtf8(), QUrl::StrictMode);
    if (!url.isValid()) {
        qCWarning(logDaemon) << "Invalid app store search url";
        finish();
        return;
    }

    QNetworkRequest request(url);
    if (m_headerProvider)
        m_headerProvider->headers().applyTo(request);

    qCDebug(logDaemon) << "Requesting app store search - Keyword length:" << m_keyword.size();
    m_reply = m_nam->get(request);
    connect(m_reply, &QNetworkReply::finished, this, &AppStoreWorker::onReplyFinished);
}

void AppStoreWorker::onReplyFinished()
{
    if (!m_reply)
        return;

    QNetworkReply *reply = m_reply;
    m_reply = nullptr;
    m_timeoutTimer->stop();
    reply->disconnect(this);

    const int httpStatus = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    const QByteArray data = reply->readAll();
    const QNetworkReply::NetworkError error = reply->error();
    reply->deleteLater();

    if (m_status.loadAcquire() != Runing)
        return;

    if (error != QNetworkReply::NoError || httpStatus != 200) {
        qCDebug(logDaemon) << "App store search request failed - HTTP:" << httpStatus
                           << "Error:" << error;
        finish();
        return;
    }

    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(data, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        qCWarning(logDaemon) << "Parse app store search response failed:" << parseError.errorString();
        finish();
        return;
    }

    const QJsonObject root = doc.object();
    if (root.value("status").toInt() != 200) {
        qCDebug(logDaemon) << "App store search business status:" << root.value("status").toInt();
        finish();
        return;
    }

    const QJsonArray cards = root.value("datas").toArray();
    QJsonObject appCard;
    bool foundAppCard = false;
    for (const QJsonValue &value : cards) {
        const QJsonObject card = value.toObject();
        const QJsonObject cardDef = card.value("card_def").toObject();
        if (cardDef.value("card_type").toInt() == 11) {
            appCard = card;
            foundAppCard = true;
            break;
        }
    }

    if (!foundAppCard) {
        qCDebug(logDaemon) << "No app list card in app store search response";
        finish();
        return;
    }

    const bool hasNextPage = appCard.value("has_next_page").toInt() != 0
            || appCard.value("has_next_page").toBool();
    const QJsonArray apps = appCard.value("datas").toArray();

    MatchedItems resultItems;
    QSet<QString> seenPackages;
    int validCandidateCount = 0;

    for (const QJsonValue &value : apps) {
        const QJsonObject app = value.toObject();
        const QString packageName = app.value("package_name").toString().trimmed();
        if (packageName.isEmpty() || seenPackages.contains(packageName))
            continue;
        seenPackages.insert(packageName);

        if (m_cache && m_cache->isInstalled(packageName))
            continue;

        validCandidateCount++;
        if (resultItems.size() >= kMaxShowCount)
            continue;

        MatchedItem item;
        item.item = packageName;
        item.name = app.value("name").toString().trimmed();
        if (item.name.isEmpty())
            item.name = packageName;
        item.icon = app.value("icon_url").toString();
        item.type = QString::fromLatin1(kAppMimeType);
        item.searcher = name();

        QVariantHash extra;
        const QString brief = app.value("brief_info").toString().trimmed();
        if (!brief.isEmpty())
            extra.insert(GRANDSEARCH_PROPERTY_ITEM_DESCRIPTION, brief);
        if (!m_keywords.isEmpty())
            extra.insert(GRANDSEARCH_PROPERTY_ITEM_KEYWORDS, m_keywords);
        extra.insert(GRANDSEARCH_PROPERTY_APPSTORE_APPID, app.value("appid").toVariant());
        extra.insert(GRANDSEARCH_PROPERTY_APPSTORE_URI, app.value("uri").toString());
        extra.insert(GRANDSEARCH_PROPERTY_ITEM_WEIGHT, 1000 - resultItems.size());
        item.extra = extra;

        resultItems.append(item);
    }

    if (validCandidateCount == 0) {
        finish();
        return;
    }

    if (hasNextPage || validCandidateCount > kMaxShowCount) {
        MatchedItem moreItem;
        moreItem.item = QStringLiteral(GRANDSEARCH_APPSTORE_SEARCH_ITEM_PREFIX)
                + QString::fromLatin1(QUrl::toPercentEncoding(m_keyword));
        moreItem.name = QCoreApplication::translate("GrandSearch::GrandSearchListDelegate",
                                                    "Search in App Store for \"%1\"").arg(m_keyword);
        moreItem.icon = QStringLiteral("deepin-app-store");
        moreItem.type = QString::fromLatin1(kSearchMimeType);
        moreItem.searcher = name();

        QVariantHash extra;
        extra.insert(GRANDSEARCH_PROPERTY_APPSTORE_SEARCH_MORE, true);
        extra.insert(GRANDSEARCH_PROPERTY_APPSTORE_KEYWORD, m_keyword);
        extra.insert(GRANDSEARCH_PROPERTY_ITEM_WEIGHT, 0);
        moreItem.extra = extra;
        resultItems.append(moreItem);
    }

    {
        QMutexLocker lk(&m_mtx);
        m_items = resultItems;
    }

    qCInfo(logDaemon) << "App store search completed - Candidates:" << validCandidateCount
                      << "Show items:" << resultItems.size()
                      << "Has next page:" << hasNextPage;

    emit unearthed(this);
    finish();
}

void AppStoreWorker::onTimeout()
{
    if (m_status.loadAcquire() != Runing || m_finished)
        return;

    qCDebug(logDaemon) << "App store search timeout";
    m_waitingCache = false;
    cleanupReply();
    finish();
}

void AppStoreWorker::finish()
{
    if (m_finished)
        return;

    m_finished = true;
    resetRequestState();

    if (m_status.loadAcquire() == Runing)
        m_status.storeRelease(Completed);

    emit asyncFinished(this);
}

void AppStoreWorker::resetRequestState()
{
    if (m_debounceTimer)
        m_debounceTimer->stop();
    if (m_timeoutTimer)
        m_timeoutTimer->stop();
    disconnectCache();
    cleanupReply();
}

void AppStoreWorker::cleanupReply()
{
    if (!m_reply)
        return;

    QNetworkReply *reply = m_reply;
    m_reply = nullptr;
    reply->disconnect(this);
    reply->abort();
    reply->deleteLater();
}

void AppStoreWorker::disconnectCache()
{
    if (m_cache)
        disconnect(m_cache, nullptr, this, nullptr);
}

void AppStoreWorker::terminate()
{
    qCDebug(logDaemon) << "Terminating app store worker - Task ID:" << m_taskID;
    m_status.storeRelease(Terminated);
    m_finished = true;
    m_waitingCache = false;
    resetRequestState();
    QMutexLocker lk(&m_mtx);
    m_items.clear();
}

ProxyWorker::Status AppStoreWorker::status()
{
    return static_cast<ProxyWorker::Status>(m_status.loadAcquire());
}

bool AppStoreWorker::hasItem() const
{
    QMutexLocker lk(&m_mtx);
    return !m_items.isEmpty();
}

MatchedItemMap AppStoreWorker::takeAll()
{
    QMutexLocker lk(&m_mtx);
    MatchedItems items = std::move(m_items);
    Q_ASSERT(m_items.isEmpty());
    lk.unlock();

    MatchedItemMap ret;
    ret.insert(GRANDSEARCH_GROUP_APPSTORE, items);
    return ret;
}
