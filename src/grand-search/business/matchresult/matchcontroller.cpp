// SPDX-FileCopyrightText: 2021 - 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "matchcontroller_p.h"
#include "matchcontroller.h"
#include "gui/datadefine.h"
#include "global/builtinsearch.h"
#include "global/grandsearchconfig.h"
#include "global/searchconfigdefine.h"
#include "utils/utils.h"

#include "interfaces/daemongrandsearchinterface.h"

#include <QLoggingCategory>

Q_DECLARE_LOGGING_CATEGORY(logGrandSearch)

using namespace GrandSearch;

MatchControllerPrivate::MatchControllerPrivate(MatchController *parent)
    : q_p(parent)
{
    qCDebug(logGrandSearch) << "Initializing MatchControllerPrivate";

    m_daemonDbus = new DaemonGrandSearchInterface(this);

    auto *config = GrandSearchConfig::instance();
    m_enableBestMatch = config->isBestMatchEnabled();
    m_firstItemLimit = config->bestMatchFirstItemLimit();
    m_firstWaitTime = config->bestMatchFirstWaitTime();
    m_bestItemMaxCount = config->bestMatchMaxCount();

    connect(config, &GrandSearchConfig::valueChanged, this, [this](const QString &configName, const QString &key) {
        if (configName != QLatin1String(GRANDSEARCH_CONFIG_NAME))
            return;

        auto *cfgObj = GrandSearchConfig::instance();
        if (key == QLatin1String(GRANDSEARCH_KEY_ENABLE_BEST_MATCH)) {
            m_enableBestMatch = cfgObj->isBestMatchEnabled();
        } else if (key == QLatin1String(GRANDSEARCH_KEY_BEST_MATCH_FIRST_ITEM_LIMIT)) {
            m_firstItemLimit = cfgObj->bestMatchFirstItemLimit();
        } else if (key == QLatin1String(GRANDSEARCH_KEY_BEST_MATCH_FIRST_WAIT_TIME)) {
            m_firstWaitTime = cfgObj->bestMatchFirstWaitTime();
        } else if (key == QLatin1String(GRANDSEARCH_KEY_BEST_MATCH_MAX_COUNT)) {
            m_bestItemMaxCount = cfgObj->bestMatchMaxCount();
        }
    });

    qCDebug(logGrandSearch) << "Match controller configuration - Best match:" << m_enableBestMatch
                            << "First item limit:" << m_firstItemLimit
                            << "First wait time:" << m_firstWaitTime
                            << "Best item max count:" << m_bestItemMaxCount;

    initConnect();
}

void MatchControllerPrivate::initConnect()
{
    connect(m_daemonDbus, &DaemonGrandSearchInterface::Matched, this, &MatchControllerPrivate::onMatched);
    connect(m_daemonDbus, &DaemonGrandSearchInterface::SearchCompleted, this, &MatchControllerPrivate::onSearchCompleted);

    qCDebug(logGrandSearch) << "Match controller D-Bus connections established";
}

void MatchControllerPrivate::onMatched(const QString &missionId)
{
    if (missionId != m_missionId || m_missionId.isEmpty()) {
        qCDebug(logGrandSearch) << "Ignoring matched signal - Mission mismatch or empty - Current:" << m_missionId
                                << "Received:" << missionId;
        return;
    }

    // 获取数据解析
    qCDebug(logGrandSearch) << "Processing matched results for mission:" << missionId;
    QByteArray matchedBytes = m_daemonDbus->MatchedBuffer(m_missionId);
    qCDebug(logGrandSearch) << "Received matched buffer for mission:" << missionId
                            << "Size:" << matchedBytes.size() << "bytes";

    QDataStream stream(&matchedBytes, QIODevice::ReadOnly);

    MatchedItemMap items;
    stream >> items;

    // 首次收到数据
    if (m_missionIdChanged) {
        m_missionIdChanged = false;

        int count = 0;
        for (const MatchedItems &itemValues : items.values()) {
            count += itemValues.count();
        }
        qCDebug(logGrandSearch) << "First data reception - Items:" << count
                                << "Limit:" << m_firstItemLimit;

        // 总数不够时，将数据放入到缓存中，并开启延迟定时器
        if (count < m_firstItemLimit) {
            qCDebug(logGrandSearch) << "Insufficient items, caching data and starting wait timer";
            Utils::updateItemsWeight(items, m_missionContent);
            for (const QString &groupName : items.keys()) {
                m_cacheItems[groupName].append(items.value(groupName));
            }
            connect(m_waitTimer.get(), &QTimer::timeout, this, &MatchControllerPrivate::sendCacheItems);
            m_waitTimer->start(m_firstWaitTime);

            return;
        } else {
            qCDebug(logGrandSearch) << "Processing initial items with best match:" << m_enableBestMatch;
            Utils::updateItemsWeight(items, m_missionContent);
            Utils::sortByWeight(items);
            if (m_enableBestMatch)
                Utils::packageBestMatch(items, m_bestItemMaxCount);
        }
    }

    if (m_waitTimer.get() && m_waitTimer->isActive()) {
        // 首次数据不够，正在缓存数据
        qCDebug(logGrandSearch) << "Caching additional items while waiting";
        Utils::updateItemsWeight(items, m_missionContent);
        for (const QString &groupName : items.keys()) {
            m_cacheItems[groupName].append(items.value(groupName));
        }

        return;
    }

    // 非首次、非缓存数据，不使用动态排序策略，直接发送
    emit q_p->matchedResult(items);

    qCDebug(logGrandSearch) << "Emitted matched results - Groups:" << items.size();
}

void MatchControllerPrivate::onSearchCompleted(const QString &missionId)
{
    if (missionId != m_missionId || m_missionId.isEmpty())
        return;

    qCDebug(logGrandSearch) << "Search completed for mission:" << missionId;
    sendCacheItems();

    // 通知界面刷新，若界面有数据不做处理，否则就刷新
    emit q_p->searchCompleted();
}

void MatchControllerPrivate::sendCacheItems()
{
    if (m_cacheItems.isEmpty())
        return;

    Utils::sortByWeight(m_cacheItems);
    if (m_enableBestMatch)
        Utils::packageBestMatch(m_cacheItems, m_bestItemMaxCount);
    emit q_p->matchedResult(m_cacheItems);
    qCDebug(logGrandSearch) << "Emitted cached results - Groups:" << m_cacheItems.size();
    m_cacheItems.clear();
}

MatchController::MatchController(QObject *parent)
    : QObject(parent), d_p(new MatchControllerPrivate(this))
{
}

MatchController::~MatchController()
{
}

void MatchController::onMissionChanged(const QString &missionId, const QString &missionContent)
{
    if (Q_UNLIKELY(missionId == d_p->m_missionId)) {
        qCDebug(logGrandSearch) << "Mission ID unchanged, ignoring - ID:" << missionId;
        return;
    }

    qCDebug(logGrandSearch) << "Mission changed - ID:" << missionId
                            << "Content:" << missionContent;

    d_p->m_missionId = missionId;
    d_p->m_missionContent = missionContent;
    d_p->m_missionIdChanged = true;
    d_p->m_cacheItems.clear();
    if (d_p->m_waitTimer.get()) {
        d_p->m_waitTimer->disconnect();
    }
    d_p->m_waitTimer.reset(new QTimer);
    d_p->m_waitTimer->setSingleShot(true);

    qCDebug(logGrandSearch) << "Mission setup completed - Ready for results";
}
