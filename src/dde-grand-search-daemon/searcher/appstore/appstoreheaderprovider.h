// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef APPSTOREHEADERPROVIDER_H
#define APPSTOREHEADERPROVIDER_H

#include <QObject>
#include <QProcess>
#include <QString>

class QNetworkRequest;

namespace GrandSearch {

struct AppStoreRequestHeaders {
    QString arch;
    QString platform;
    QString language;
    QString region;
    QString clientVersion;
    QString baselineMainVersion;
    QString baselineVersion;
    QString osBuild;
    QString supFeatures;

    void applyTo(QNetworkRequest &request) const;
};

class AppStoreHeaderProvider : public QObject
{
    Q_OBJECT
public:
    explicit AppStoreHeaderProvider(QObject *parent = nullptr);
    ~AppStoreHeaderProvider() override;

    AppStoreRequestHeaders headers() const;

private slots:
    void onClientVersionFinished(int exitCode, QProcess::ExitStatus exitStatus);
    void onLinglongSupportFinished();

private:
    AppStoreRequestHeaders m_headers;
    QProcess *m_versionProcess = nullptr;
};

}

#endif // APPSTOREHEADERPROVIDER_H
