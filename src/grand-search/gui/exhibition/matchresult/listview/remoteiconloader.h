// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef REMOTEICONLOADER_H
#define REMOTEICONLOADER_H

#include <QHash>
#include <QObject>
#include <QPixmap>
#include <QSet>
#include <QStringList>

class QNetworkAccessManager;
class QNetworkReply;

namespace GrandSearch {

class RemoteIconLoader : public QObject
{
    Q_OBJECT
public:
    explicit RemoteIconLoader(QObject *parent = nullptr);
    ~RemoteIconLoader() override;

    // 返回已缓存图标；未缓存时异步发起 HTTPS 请求，返回空 QPixmap
    QPixmap icon(const QString &url);

signals:
    void iconReady(const QString &url, const QPixmap &pixmap);

private:
    void requestIcon(const QString &url);
    void cacheIcon(const QString &url, const QPixmap &pixmap);
    static bool isHttpsUrl(const QString &url);

    QNetworkAccessManager *m_networkManager = nullptr;
    QHash<QString, QPixmap> m_cache;
    QStringList m_cacheOrder;
    QSet<QString> m_pendingUrls;
};

}

#endif // REMOTEICONLOADER_H
