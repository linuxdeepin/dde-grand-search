// SPDX-FileCopyrightText: 2021 - 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "statictextworker.h"
#include "global/builtinsearch.h"
#include "global/searchconfigdefine.h"
#include "global/grandsearchconfig.h"
#include "global/searchengineutils.h"

#include <QLoggingCategory>

Q_DECLARE_LOGGING_CATEGORY(logDaemon)

using namespace GrandSearch;

StaticTextWorker::StaticTextWorker(const QString &name, QObject *parent)
    : ProxyWorker(name, parent)
{
    qCDebug(logDaemon) << "StaticTextWorker constructor - Name:" << name;
}

void StaticTextWorker::setContext(const QString &context)
{
    if (context.isEmpty()) {
        qCWarning(logDaemon) << "Search context is empty";
        return;
    }
    qCDebug(logDaemon) << "Setting search context:" << context;
    m_context = context;
}

bool StaticTextWorker::isAsync() const
{
    // 同步搜索，需分配线程资源
    return false;
}

bool StaticTextWorker::working(void *context)
{
    if (!m_status.testAndSetRelease(Ready, Runing)) {
        qCWarning(logDaemon) << "Failed to start worker - Invalid state transition";
        return false;
    }

    Q_UNUSED(context);
    if (m_context.isEmpty()) {
        qCDebug(logDaemon) << "Empty search context, completing search";
        m_status.storeRelease(Completed);
        return true;
    }

    qCDebug(logDaemon) << "Starting web search with context:" << m_context;

    auto *config = GrandSearchConfig::instance();
    const QString searchEngine = config->defaultSearchEngine();
    const QString customUrl = config->customSearchEngineUrl();
    const auto resolved = SearchEngineUtils::resolveUrlTemplate(searchEngine, customUrl);
    if (resolved.fallback) {
        qCWarning(logDaemon) << "Invalid search engine configuration, fallback to default engine - Engine:"
                             << searchEngine << "Custom URL:" << customUrl;
    }
    const QString &defaultUrl = resolved.urlTemplate;
    qCDebug(logDaemon) << "Using search engine:" << searchEngine << "URL template:" << defaultUrl;

    MatchedItem ret;
    QString encodeString(QUrl::toPercentEncoding(m_context));
    QString url = defaultUrl.arg(QString(encodeString));

    ret.item = url;
    ret.name = tr("Search for \"%1\"").arg(m_context);
    ret.type = "x-scheme-handler/http";
    ret.icon = ret.type;   // 给一个无效的图标名，由前端寻找默认浏览器图标
    ret.searcher = name();

    {
        QMutexLocker lk(&m_mtx);
        m_items.append(ret);
    }

    m_status.storeRelease(Completed);

    qCInfo(logDaemon) << "Search completed - Generated URL:" << url;
    // 不能使用QTimer延迟发送，会出现任务结束后再发信号，此时已经无效。
    QThread::msleep(100);
    emit unearthed(this);

    return true;
}

void StaticTextWorker::terminate()
{
    m_status.storeRelease(Terminated);
}

ProxyWorker::Status StaticTextWorker::status()
{
    return static_cast<ProxyWorker::Status>(m_status.loadAcquire());
}

bool StaticTextWorker::hasItem() const
{
    QMutexLocker lk(&m_mtx);
    return !m_items.isEmpty();
}

MatchedItemMap StaticTextWorker::takeAll()
{
    QMutexLocker lk(&m_mtx);
    MatchedItems items = std::move(m_items);

    Q_ASSERT(m_items.isEmpty());
    lk.unlock();

    // 添加分组
    MatchedItemMap ret;
    ret.insert(group(), items);
    qCDebug(logDaemon) << "Retrieved" << items.size() << "items from group:" << group();

    return ret;
}

QString StaticTextWorker::group() const
{
    return GRANDSEARCH_GROUP_WEB;
}
