// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "appstoresearcher.h"
#include "appstoreheaderprovider.h"
#include "appstorepackagecache.h"
#include "appstoreworker.h"
#include "global/builtinsearch.h"

#include <QFileInfo>
#include <QLoggingCategory>
#include <QTimer>

Q_DECLARE_LOGGING_CATEGORY(logDaemon)

using namespace GrandSearch;

AppStoreSearcher::AppStoreSearcher(QObject *parent)
    : Searcher(parent)
{
    qCDebug(logDaemon) << "AppStoreSearcher constructor";

    m_headerProvider = new AppStoreHeaderProvider(this);
    m_cache = new AppStorePackageCache(this);
    QTimer::singleShot(0, m_cache, &AppStorePackageCache::ensureLoaded);
}

AppStoreSearcher::~AppStoreSearcher()
{
}

QString AppStoreSearcher::name() const
{
    return GRANDSEARCH_CLASS_APPSTORE;
}

bool AppStoreSearcher::isActive() const
{
    static const QStringList appStoreFiles = {
        QStringLiteral("/usr/share/applications/deepin-app-store.desktop"),
        QStringLiteral("/usr/share/dbus-1/services/com.home.appstore.client.service")
    };

    for (const QString &file : appStoreFiles) {
        if (QFileInfo::exists(file)) {
            return true;
        }
    }

    qCDebug(logDaemon) << "AppStoreSearcher inactive: app store client not found";
    return false;
}

bool AppStoreSearcher::activate()
{
    return isActive();
}

ProxyWorker *AppStoreSearcher::createWorker() const
{
    qCDebug(logDaemon) << "Creating AppStoreWorker";
    return new AppStoreWorker(name(), m_cache, m_headerProvider);
}

bool AppStoreSearcher::action(const QString &action, const QString &item)
{
    Q_UNUSED(action)
    Q_UNUSED(item)
    qCWarning(logDaemon) << "Unsupported action requested - Action:" << action;
    return false;
}
