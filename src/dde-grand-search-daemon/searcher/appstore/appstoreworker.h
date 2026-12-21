// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef APPSTOREWORKER_H
#define APPSTOREWORKER_H

#include "searcher/proxyworker.h"

#include <QMutex>
#include <QPointer>
#include <QStringList>

class QNetworkAccessManager;
class QNetworkReply;
class QNetworkRequest;
class QTimer;

namespace GrandSearch {

class AppStorePackageCache;
class AppStoreHeaderProvider;
class AppStoreWorker : public ProxyWorker
{
    Q_OBJECT
public:
    explicit AppStoreWorker(const QString &name, AppStorePackageCache *cache,
                            AppStoreHeaderProvider *headerProvider, QObject *parent = nullptr);
    ~AppStoreWorker() override;

    void setContext(const QString &context) override;
    bool isAsync() const override;
    bool working(void *context) override;
    void terminate() override;
    Status status() override;
    bool hasItem() const override;
    MatchedItemMap takeAll() override;

private slots:
    void onStart(const QString &taskID);
    void onDebounceTimeout();
    void onCacheReady();
    void onCacheFailed();
    void onReplyFinished();
    void onTimeout();

private:
    void sendRequest();
    void finish();
    void cleanupReply();
    void disconnectCache();
    void resetRequestState();

    static bool parseSearchContext(const QString &context, QStringList &keywords);
    static bool isValidKeyword(const QString &keyword);

    QAtomicInt m_status = Ready;
    QPointer<AppStorePackageCache> m_cache;
    AppStoreHeaderProvider *m_headerProvider = nullptr;
    QNetworkAccessManager *m_nam = nullptr;
    QNetworkReply *m_reply = nullptr;
    QTimer *m_debounceTimer = nullptr;
    QTimer *m_timeoutTimer = nullptr;

    QString m_taskID;
    QString m_keyword;
    QStringList m_keywords;
    bool m_waitingCache = false;
    bool m_finished = false;

    mutable QMutex m_mtx;
    MatchedItems m_items;
};

}

#endif // APPSTOREWORKER_H
