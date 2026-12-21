// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "remoteiconloader.h"

#include <QDebug>
#include <QLoggingCategory>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrl>

Q_DECLARE_LOGGING_CATEGORY(logGrandSearch)

using namespace GrandSearch;

namespace {
constexpr int kMaxCacheCount = 100;
}

RemoteIconLoader::RemoteIconLoader(QObject *parent)
    : QObject(parent),
      m_networkManager(new QNetworkAccessManager(this))
{
}

RemoteIconLoader::~RemoteIconLoader()
{
}

bool RemoteIconLoader::isHttpsUrl(const QString &url)
{
    const QUrl qurl(url);
    return qurl.isValid() && qurl.scheme().compare(QLatin1String("https"), Qt::CaseInsensitive) == 0;
}

QPixmap RemoteIconLoader::icon(const QString &url)
{
    if (!isHttpsUrl(url))
        return {};

    if (m_cache.contains(url)) {
        // 访问即更新 LRU 顺序
        m_cacheOrder.removeOne(url);
        m_cacheOrder.append(url);
        return m_cache.value(url);
    }

    requestIcon(url);
    return {};
}

void RemoteIconLoader::requestIcon(const QString &url)
{
    if (m_pendingUrls.contains(url) || m_cache.contains(url) || !isHttpsUrl(url))
        return;

    m_pendingUrls.insert(url);
    QNetworkReply *reply = m_networkManager->get(QNetworkRequest(QUrl(url)));
    connect(reply, &QNetworkReply::finished, this, [this, reply, url]() {
        const QNetworkReply::NetworkError error = reply->error();
        const QByteArray data = reply->readAll();
        reply->deleteLater();
        m_pendingUrls.remove(url);

        if (error != QNetworkReply::NoError) {
            qCDebug(logGrandSearch) << "Load remote icon failed:" << error;
            return;
        }

        QPixmap pixmap;
        if (!pixmap.loadFromData(data)) {
            qCDebug(logGrandSearch) << "Decode remote icon failed";
            return;
        }

        cacheIcon(url, pixmap);
        emit iconReady(url, pixmap);
    });
}

void RemoteIconLoader::cacheIcon(const QString &url, const QPixmap &pixmap)
{
    if (url.isEmpty() || pixmap.isNull())
        return;

    if (!m_cache.contains(url)) {
        while (m_cacheOrder.size() >= kMaxCacheCount) {
            const QString oldest = m_cacheOrder.takeFirst();
            m_cache.remove(oldest);
        }
        m_cache.insert(url, pixmap);
    }
    m_cacheOrder.removeOne(url);
    m_cacheOrder.append(url);
}
