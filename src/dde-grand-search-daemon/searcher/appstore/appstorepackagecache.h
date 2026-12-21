// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef APPSTOREPACKAGECACHE_H
#define APPSTOREPACKAGECACHE_H

#include <QObject>
#include <QSet>
#include <QStringList>
#include <QTimer>

class QDBusPendingCallWatcher;

namespace GrandSearch {

class AppStorePackageCache : public QObject
{
    Q_OBJECT
public:
    explicit AppStorePackageCache(QObject *parent = nullptr);
    ~AppStorePackageCache() override;

    bool isReady() const;
    bool isInstalled(const QString &packageName) const;
    void ensureLoaded();

    static QString normalizePackageName(const QString &packageName);

signals:
    void ready();
    void failed();

private slots:
    void onLocalPackageListFinished(QDBusPendingCallWatcher *watcher);
    void onRequestTimeout();
    void onRefreshTimeout();
    void onPackageSignal();
    void onPackageChanged();

private:
    void startRequest();
    bool parseLocalPackageList(const QStringList &entries);

    QSet<QString> m_installedPackages;
    bool m_ready = false;
    bool m_loading = false;
    qint64 m_lastSuccessMs = 0;
    qint64 m_lastAttemptMs = 0;
    QDBusPendingCallWatcher *m_watcher = nullptr;
    QTimer m_refreshTimer;
    QTimer m_requestTimeout;
    QTimer m_signalRefreshTimer;
};

}

#endif // APPSTOREPACKAGECACHE_H
