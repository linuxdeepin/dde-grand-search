// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "appstoreheaderprovider.h"

#include <DConfig>
#include <DSysInfo>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCall>
#include <QDBusPendingCallWatcher>
#include <QDBusVariant>

#include <QDebug>
#include <QLocale>
#include <QLoggingCategory>
#include <QNetworkRequest>
#include <QProcess>
#include <QSysInfo>

Q_DECLARE_LOGGING_CATEGORY(logDaemon)

DCORE_USE_NAMESPACE

using namespace GrandSearch;

namespace {
constexpr char kAppStoreService[] = "com.home.appstore.daemon";
constexpr char kAppStorePath[] = "/appstore";
constexpr char kAppStoreInterface[] = "com.home.appstore.daemon.interface";

QString supFeaturesForLinglong(bool supported)
{
    // 与商店客户端一致：根据是否支持玲珑包计算能力位掩码。
    return QString::number(supported ? 0x3f : 0x0d, 2);
}

QString detectSystemArch()
{
    const QString cpu = QSysInfo::currentCpuArchitecture();
    if (cpu == QLatin1String("x86_64"))
        return QStringLiteral("amd64");
    if (cpu == QLatin1String("i386"))
        return QStringLiteral("i386");
    if (cpu == QLatin1String("arm64") || cpu == QLatin1String("aarch64"))
        return QStringLiteral("arm64");
    if (cpu.contains(QLatin1String("loongarch")))
        return QStringLiteral("loongarch64");
    if (cpu == QLatin1String("sw_64"))
        return QStringLiteral("sw_64");
    return cpu;
}

QString detectSystemRegion()
{
    QString region;
    DConfig *dcfg = DConfig::createGeneric(QStringLiteral("org.deepin.region-format"));
    if (dcfg) {
        region = dcfg->value(QStringLiteral("country")).toString().trimmed();
        delete dcfg;
    }
    if (region.isEmpty())
        region = QLocale::system().name().section('_', 1);
    if (region.isEmpty())
        region = QStringLiteral("CN");
    return region;
}
}

void AppStoreRequestHeaders::applyTo(QNetworkRequest &request) const
{
    const auto setHeader = [&request](const char *name, const QString &value) {
        if (!value.isEmpty())
            request.setRawHeader(name, value.toUtf8());
    };

    setHeader("arch", arch);
    setHeader("platform", platform);
    setHeader("language", language);
    setHeader("region", region);
    setHeader("client_version", clientVersion);
    setHeader("baseline_main_version", baselineMainVersion);
    setHeader("baseline_version", baselineVersion);
    setHeader("os_build", osBuild);
    setHeader("supfeatures", supFeatures);
}

AppStoreHeaderProvider::AppStoreHeaderProvider(QObject *parent)
    : QObject(parent)
{
    // 与商店客户端保持一致，使用英文环境读取发行版本名称（如 Professional）
    m_headers.arch = detectSystemArch();
    m_headers.platform = DSysInfo::uosEditionName(QLocale(QLocale::English));
    m_headers.language = QLocale::system().name();
    m_headers.region = detectSystemRegion();
    m_headers.baselineMainVersion = DSysInfo::majorVersion();
    m_headers.baselineVersion = DSysInfo::minorVersion();
    m_headers.osBuild = DSysInfo::buildVersion();
    m_headers.supFeatures = supFeaturesForLinglong(false);

    // 版本信息和玲珑包支持状态均异步获取，避免阻塞搜索路径
    QDBusMessage propertyMessage = QDBusMessage::createMethodCall(
            QString::fromLatin1(kAppStoreService),
            QString::fromLatin1(kAppStorePath),
            QStringLiteral("org.freedesktop.DBus.Properties"),
            QStringLiteral("Get"));
    propertyMessage << QString::fromLatin1(kAppStoreInterface)
                    << QStringLiteral("IsLinglongSupported");
    QDBusPendingCall propertyCall = QDBusConnection::systemBus().asyncCall(propertyMessage, 3000);
    if (propertyCall.isError()) {
        qCDebug(logDaemon) << "Failed to request linglong support state:" << propertyCall.error().message();
    } else {
        auto *watcher = new QDBusPendingCallWatcher(propertyCall, this);
        connect(watcher, &QDBusPendingCallWatcher::finished,
                this, &AppStoreHeaderProvider::onLinglongSupportFinished);
    }

    m_versionProcess = new QProcess(this);
    connect(m_versionProcess,
            QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, &AppStoreHeaderProvider::onClientVersionFinished);
    m_versionProcess->start(QStringLiteral("dpkg-query"),
                            { QStringLiteral("-W"), QStringLiteral("-f=${Version}"),
                              QStringLiteral("deepin-app-store") });
}

AppStoreHeaderProvider::~AppStoreHeaderProvider()
{
    if (m_versionProcess) {
        m_versionProcess->disconnect(this);
        m_versionProcess->kill();
    }
}

AppStoreRequestHeaders AppStoreHeaderProvider::headers() const
{
    return m_headers;
}

void AppStoreHeaderProvider::onLinglongSupportFinished()
{
    auto *watcher = qobject_cast<QDBusPendingCallWatcher *>(sender());
    if (!watcher)
        return;
    watcher->deleteLater();

    const QDBusMessage reply = watcher->reply();
    if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().isEmpty()) {
        qCDebug(logDaemon) << "Failed to get linglong support state:" << reply.errorMessage();
        return;
    }

    QVariant value = reply.arguments().first();
    if (value.userType() == qMetaTypeId<QDBusVariant>())
        value = value.value<QDBusVariant>().variant();

    const bool supported = value.toBool();
    m_headers.supFeatures = supFeaturesForLinglong(supported);
    qCDebug(logDaemon) << "Loaded app store linglong support:" << supported;
}

void AppStoreHeaderProvider::onClientVersionFinished(int exitCode, QProcess::ExitStatus exitStatus)
{
    if (exitStatus == QProcess::NormalExit && exitCode == 0 && m_versionProcess) {
        m_headers.clientVersion = QString::fromLocal8Bit(m_versionProcess->readAllStandardOutput()).trimmed();
        qCDebug(logDaemon) << "Loaded app store client version:" << m_headers.clientVersion;
    } else {
        qCDebug(logDaemon) << "Failed to read app store client version";
    }
    if (m_versionProcess) {
        m_versionProcess->deleteLater();
        m_versionProcess = nullptr;
    }
}
