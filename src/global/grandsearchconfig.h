// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef GRANDSEARCHCONFIG_H
#define GRANDSEARCHCONFIG_H

#include <atomic>

#include <QHash>
#include <QObject>
#include <QReadWriteLock>
#include <QString>
#include <QVariant>

namespace Dtk {
namespace Core {
class DConfig;
}
}

namespace GrandSearch {

/**
 * @brief 全局搜索配置单例
 *
 * 进程内持久化持有 DConfig 对象，缓存注册配置的全部键值，
 * 通过 valueChanged 信号向外部模块通知配置变化，避免频繁访问 DConfig/DBus。
 * 配置默认值统一由 DConfig schema 提供；DConfig 不可用时记录日志，通用 value 接口返回调用方 fallback。
 */
class GrandSearchConfig : public QObject
{
    Q_OBJECT
public:
    static GrandSearchConfig *instance();

    void init();

    bool isValid(const QString &config) const;

    QVariant value(const QString &config, const QString &key, const QVariant &fallback = QVariant()) const;
    bool setValue(const QString &config, const QString &key, const QVariant &value);

    bool isReadOnly(const QString &config, const QString &key) const;
    bool isDefaultValue(const QString &config, const QString &key) const;

    // 全局搜索配置快捷访问接口
    bool isFileSearchEnabled() const;
    bool setFileSearchEnabled(bool enabled);
    bool isFolderSearchEnabled() const;
    bool setFolderSearchEnabled(bool enabled);
    bool isDocumentSearchEnabled() const;
    bool setDocumentSearchEnabled(bool enabled);
    bool isVideoSearchEnabled() const;
    bool setVideoSearchEnabled(bool enabled);
    bool isAudioSearchEnabled() const;
    bool setAudioSearchEnabled(bool enabled);
    bool isPictureSearchEnabled() const;
    bool setPictureSearchEnabled(bool enabled);
    bool isSettingSearchEnabled() const;
    bool setSettingSearchEnabled(bool enabled);
    bool isAppSearchEnabled() const;
    bool setAppSearchEnabled(bool enabled);
    bool isAppStoreSearchEnabled() const;
    bool setAppStoreSearchEnabled(bool enabled);
    bool isWebSearchEnabled() const;
    bool setWebSearchEnabled(bool enabled);

    bool isSemanticSearchEnabled() const;
    bool setSemanticSearchEnabled(bool enabled);

    bool isTailerShowParentDir() const;
    bool setTailerShowParentDir(bool enabled);

    bool isBestMatchEnabled() const;
    bool setBestMatchEnabled(bool enabled);
    int bestMatchFirstItemLimit() const;
    bool setBestMatchFirstItemLimit(int limit);
    int bestMatchFirstWaitTime() const;
    bool setBestMatchFirstWaitTime(int waitTime);
    int bestMatchMaxCount() const;
    bool setBestMatchMaxCount(int maxCount);

    bool isExperiencePlanEnabled() const;
    bool setExperiencePlanEnabled(bool enabled);

    bool isAuthPromptDismissed() const;
    bool setAuthPromptDismissed(bool dismissed);

    QString defaultSearchEngine() const;
    bool setDefaultSearchEngine(const QString &engine);
    QString customSearchEngineUrl() const;
    bool setCustomSearchEngineUrl(const QString &url);

    // 文管搜索配置快捷访问接口
    bool isFileIndexSearchEnabled() const;
    bool setFileIndexSearchEnabled(bool enabled);
    bool isFullTextSearchEnabled() const;
    bool setFullTextSearchEnabled(bool enabled);
    bool isOcrTextSearchEnabled() const;
    bool setOcrTextSearchEnabled(bool enabled);

signals:
    void valueChanged(const QString &config, const QString &key);

private slots:
    void onDConfigValueChanged(const QString &config, const QString &key);

protected:
    explicit GrandSearchConfig(QObject *parent = nullptr);
    ~GrandSearchConfig() override = default;

private:
    struct ConfigEntry
    {
        QString appId;
        QString name;
        Dtk::Core::DConfig *dconfig = nullptr;
        bool valid = false;
        QHash<QString, QVariant> cache;
    };

    void addConfig(const QString &appId, const QString &config);

    mutable QReadWriteLock m_lock;
    QHash<QString, ConfigEntry> m_configs;
    std::atomic<bool> m_initialized { false };
};

}

#endif // GRANDSEARCHCONFIG_H
