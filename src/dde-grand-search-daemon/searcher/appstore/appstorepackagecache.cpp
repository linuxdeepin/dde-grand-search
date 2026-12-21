// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "appstorepackagecache.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCall>
#include <QDBusPendingCallWatcher>
#include <QDateTime>
#include <QLoggingCategory>

Q_DECLARE_LOGGING_CATEGORY(logDaemon)

using namespace GrandSearch;

namespace {
constexpr char kService[] = "com.home.appstore.daemon";
constexpr char kPath[] = "/appstore";
constexpr char kInterface[] = "com.home.appstore.daemon.interface";
constexpr char kGetLocalPackageList[] = "GetLocalPackageList";
constexpr int kRequestTimeoutMs = 3000;
constexpr int kRefreshIntervalMs = 60 * 1000;
constexpr int kSignalRefreshDelayMs = 500;
constexpr qint64 kRetryIntervalMs = 2000;
}

AppStorePackageCache::AppStorePackageCache(QObject *parent)
    : QObject(parent)
{
    m_refreshTimer.setSingleShot(true);
    m_refreshTimer.setInterval(kRefreshIntervalMs);
    connect(&m_refreshTimer, &QTimer::timeout, this, &AppStorePackageCache::onRefreshTimeout);

    m_requestTimeout.setSingleShot(true);
    m_requestTimeout.setInterval(kRequestTimeoutMs);
    connect(&m_requestTimeout, &QTimer::timeout, this, &AppStorePackageCache::onRequestTimeout);

    m_signalRefreshTimer.setSingleShot(true);
    m_signalRefreshTimer.setInterval(kSignalRefreshDelayMs);
    connect(&m_signalRefreshTimer, &QTimer::timeout, this, &AppStorePackageCache::onPackageSignal);

    QDBusConnection bus = QDBusConnection::systemBus();
    if (bus.isConnected()) {
        const QStringList signalNames = {
            QStringLiteral("sigStartInstall"),
            QStringLiteral("sigCancelInstall"),
            QStringLiteral("sigRemovePackageFromHook"),
            QStringLiteral("sigLocalAppsUpgradeNotify")
        };
        for (const QString &signalName : signalNames) {
            if (!bus.connect(kService, kPath, kInterface, signalName,
                             this, SLOT(onPackageChanged()))) {
                qCDebug(logDaemon) << "Failed to subscribe app store package signal:" << signalName;
            }
        }
    }
}

AppStorePackageCache::~AppStorePackageCache()
{
    if (m_watcher) {
        m_watcher->disconnect(this);
        m_watcher->deleteLater();
        m_watcher = nullptr;
    }
}

bool AppStorePackageCache::isReady() const
{
    return m_ready;
}

QString AppStorePackageCache::normalizePackageName(const QString &packageName)
{
    QString name = packageName.trimmed();
    int colon = name.lastIndexOf(':');
    if (colon > 0 && colon + 1 < name.size()) {
        bool ok = false;
        name.mid(colon + 1).toInt(&ok);
        if (ok)
            name.truncate(colon);
    }
    return name;
}

bool AppStorePackageCache::isInstalled(const QString &packageName) const
{
    if (!m_ready)
        return false;

    const QString normalized = normalizePackageName(packageName);
    return m_installedPackages.contains(normalized);
}

void AppStorePackageCache::ensureLoaded()
{
    if (m_loading)
        return;

    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    const bool stale = !m_ready || (now - m_lastSuccessMs) >= kRefreshIntervalMs;
    if (!stale)
        return;

    if (!m_ready && m_lastAttemptMs > 0 && (now - m_lastAttemptMs) < kRetryIntervalMs) {
        qCDebug(logDaemon) << "App store package list recently failed, skipping retry";
        QTimer::singleShot(0, this, [this]() { emit failed(); });
        return;
    }

    startRequest();
}

void AppStorePackageCache::startRequest()
{
    if (m_loading)
        return;

    m_loading = true;
    m_lastAttemptMs = QDateTime::currentMSecsSinceEpoch();

    QDBusMessage message = QDBusMessage::createMethodCall(kService, kPath, kInterface, kGetLocalPackageList);
    QDBusPendingCall call = QDBusConnection::systemBus().asyncCall(message, kRequestTimeoutMs + 1000);
    if (call.isError()) {
        qCWarning(logDaemon) << "Failed to request local package list:" << call.error().message();
        m_loading = false;
        m_refreshTimer.start();
        if (!m_ready)
            emit failed();
        return;
    }

    m_watcher = new QDBusPendingCallWatcher(call, this);
    connect(m_watcher, &QDBusPendingCallWatcher::finished,
            this, &AppStorePackageCache::onLocalPackageListFinished);
    m_requestTimeout.start();
}

void AppStorePackageCache::onLocalPackageListFinished(QDBusPendingCallWatcher *watcher)
{
    if (watcher != m_watcher) {
        watcher->deleteLater();
        return;
    }

    m_requestTimeout.stop();
    m_watcher = nullptr;
    m_loading = false;

    QDBusMessage reply = watcher->reply();
    watcher->deleteLater();

    if (reply.type() != QDBusMessage::ReplyMessage) {
        qCWarning(logDaemon) << "Failed to get local package list:" << reply.errorMessage();
        m_refreshTimer.start();
        if (!m_ready)
            emit failed();
        return;
    }

    const QVariantList args = reply.arguments();
    if (args.isEmpty()) {
        qCWarning(logDaemon) << "Empty reply for local package list";
        m_refreshTimer.start();
        if (!m_ready)
            emit failed();
        return;
    }

    const QStringList entries = args.first().toStringList();
    if (!parseLocalPackageList(entries)) {
        qCWarning(logDaemon) << "Parse local package list failed";
        m_refreshTimer.start();
        if (!m_ready)
            emit failed();
        return;
    }

    m_ready = true;
    m_lastSuccessMs = QDateTime::currentMSecsSinceEpoch();
    m_refreshTimer.start();
    qCInfo(logDaemon) << "Local package cache updated, installed packages:" << m_installedPackages.size();
    emit ready();
}

bool AppStorePackageCache::parseLocalPackageList(const QStringList &entries)
{
    QSet<QString> packages;
    for (const QString &entry : entries) {
        if (entry.isEmpty())
            continue;

        QString content = entry;
        if (content.startsWith('{'))
            content.remove(0, 1);
        int spaceIndex = content.indexOf(' ');
        if (spaceIndex > 0)
            content.truncate(spaceIndex);
        if (content.endsWith('}'))
            content.chop(1);

        const QString packageName = normalizePackageName(content);
        if (!packageName.isEmpty())
            packages.insert(packageName);
    }

    if (packages.isEmpty())
        return false;

    m_installedPackages = packages;
    return true;
}

void AppStorePackageCache::onRequestTimeout()
{
    if (!m_loading)
        return;

    if (m_watcher) {
        m_watcher->disconnect(this);
        m_watcher->deleteLater();
        m_watcher = nullptr;
    }
    m_loading = false;
    qCWarning(logDaemon) << "GetLocalPackageList request timeout";
    m_refreshTimer.start();
    if (!m_ready)
        emit failed();
}

void AppStorePackageCache::onRefreshTimeout()
{
    if (m_loading)
        return;

    startRequest();
}

void AppStorePackageCache::onPackageSignal()
{
    if (m_loading)
        return;
    startRequest();
}

void AppStorePackageCache::onPackageChanged()
{
    m_signalRefreshTimer.start();
}
