// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "grandsearchconfig.h"
#include "global/searchconfigdefine.h"

#include <DConfig>

#include <QLoggingCategory>

Q_LOGGING_CATEGORY(logGrandSearchConfig, "org.deepin.dde.GrandSearch.Config")

using namespace GrandSearch;
DCORE_USE_NAMESPACE

namespace {

class GrandSearchConfigGlobal : public GrandSearchConfig
{
};
Q_GLOBAL_STATIC(GrandSearchConfigGlobal, grandSearchConfigGlobal)

}   // namespace

GrandSearchConfig::GrandSearchConfig(QObject *parent)
    : QObject(parent)
{
    addConfig(GRANDSEARCH_CONFIG_APP_ID, GRANDSEARCH_CONFIG_NAME);
    addConfig(GRANDSEARCH_FILE_MANAGER_CONFIG_APP_ID,
              GRANDSEARCH_FILE_MANAGER_SEARCH_CONFIG_NAME);
}

GrandSearchConfig *GrandSearchConfig::instance()
{
    GrandSearchConfig *ins = grandSearchConfigGlobal;
    ins->init();
    return ins;
}

void GrandSearchConfig::addConfig(const QString &appId, const QString &config)
{
    ConfigEntry entry;
    entry.appId = appId;
    entry.name = config;
    m_configs.insert(config, entry);
}

void GrandSearchConfig::init()
{
    if (m_initialized.load(std::memory_order_acquire))
        return;

    QWriteLocker locker(&m_lock);
    if (m_initialized.load(std::memory_order_relaxed))
        return;
    m_initialized.store(true, std::memory_order_release);

    for (auto it = m_configs.begin(); it != m_configs.end(); ++it) {
        const QString config = it.key();
        ConfigEntry &entry = it.value();
        if (entry.valid && entry.dconfig)
            continue;

        DConfig *dcfg = DConfig::create(entry.appId, entry.name, QString(), this);
        if (!dcfg) {
            qCWarning(logGrandSearchConfig) << "Failed to create DConfig:" << entry.appId << entry.name;
            continue;
        }
        if (!dcfg->isValid()) {
            qCWarning(logGrandSearchConfig) << "DConfig is invalid:" << entry.appId << entry.name;
            delete dcfg;
            continue;
        }

        entry.dconfig = dcfg;
        entry.valid = true;
        entry.cache.clear();

        const QStringList keys = dcfg->keyList();
        for (const QString &key : keys) {
            entry.cache.insert(key, dcfg->value(key));
        }

        connect(dcfg, &DConfig::valueChanged, this, [this, config](const QString &key) {
            onDConfigValueChanged(config, key);
        });

        qCDebug(logGrandSearchConfig) << "DConfig initialized:" << entry.appId << entry.name
                                      << "cached keys:" << entry.cache.size();
    }
}

bool GrandSearchConfig::isValid(const QString &config) const
{
    QReadLocker locker(&m_lock);
    auto it = m_configs.constFind(config);
    return it != m_configs.cend() && it->valid && it->dconfig;
}

QVariant GrandSearchConfig::value(const QString &config, const QString &key, const QVariant &fallback) const
{
    QReadLocker locker(&m_lock);
    auto it = m_configs.constFind(config);
    if (it == m_configs.cend())
        return fallback;

    auto cacheIt = it->cache.constFind(key);
    if (cacheIt != it->cache.cend())
        return cacheIt.value();

    return fallback;
}

bool GrandSearchConfig::isFileSearchEnabled() const
{
    return value(GRANDSEARCH_CONFIG_NAME, GRANDSEARCH_KEY_ENABLE_FILE_SEARCH).toBool();
}

bool GrandSearchConfig::setFileSearchEnabled(bool enabled)
{
    return setValue(GRANDSEARCH_CONFIG_NAME, GRANDSEARCH_KEY_ENABLE_FILE_SEARCH, enabled);
}

bool GrandSearchConfig::isFolderSearchEnabled() const
{
    return value(GRANDSEARCH_CONFIG_NAME, GRANDSEARCH_KEY_ENABLE_FOLDER_SEARCH).toBool();
}

bool GrandSearchConfig::setFolderSearchEnabled(bool enabled)
{
    return setValue(GRANDSEARCH_CONFIG_NAME, GRANDSEARCH_KEY_ENABLE_FOLDER_SEARCH, enabled);
}

bool GrandSearchConfig::isDocumentSearchEnabled() const
{
    return value(GRANDSEARCH_CONFIG_NAME, GRANDSEARCH_KEY_ENABLE_DOCUMENT_SEARCH).toBool();
}

bool GrandSearchConfig::setDocumentSearchEnabled(bool enabled)
{
    return setValue(GRANDSEARCH_CONFIG_NAME, GRANDSEARCH_KEY_ENABLE_DOCUMENT_SEARCH, enabled);
}

bool GrandSearchConfig::isVideoSearchEnabled() const
{
    return value(GRANDSEARCH_CONFIG_NAME, GRANDSEARCH_KEY_ENABLE_VIDEO_SEARCH).toBool();
}

bool GrandSearchConfig::setVideoSearchEnabled(bool enabled)
{
    return setValue(GRANDSEARCH_CONFIG_NAME, GRANDSEARCH_KEY_ENABLE_VIDEO_SEARCH, enabled);
}

bool GrandSearchConfig::isAudioSearchEnabled() const
{
    return value(GRANDSEARCH_CONFIG_NAME, GRANDSEARCH_KEY_ENABLE_AUDIO_SEARCH).toBool();
}

bool GrandSearchConfig::setAudioSearchEnabled(bool enabled)
{
    return setValue(GRANDSEARCH_CONFIG_NAME, GRANDSEARCH_KEY_ENABLE_AUDIO_SEARCH, enabled);
}

bool GrandSearchConfig::isPictureSearchEnabled() const
{
    return value(GRANDSEARCH_CONFIG_NAME, GRANDSEARCH_KEY_ENABLE_PICTURE_SEARCH).toBool();
}

bool GrandSearchConfig::setPictureSearchEnabled(bool enabled)
{
    return setValue(GRANDSEARCH_CONFIG_NAME, GRANDSEARCH_KEY_ENABLE_PICTURE_SEARCH, enabled);
}

bool GrandSearchConfig::isSettingSearchEnabled() const
{
    return value(GRANDSEARCH_CONFIG_NAME, GRANDSEARCH_KEY_ENABLE_SETTING_SEARCH).toBool();
}

bool GrandSearchConfig::setSettingSearchEnabled(bool enabled)
{
    return setValue(GRANDSEARCH_CONFIG_NAME, GRANDSEARCH_KEY_ENABLE_SETTING_SEARCH, enabled);
}

bool GrandSearchConfig::isAppSearchEnabled() const
{
    return value(GRANDSEARCH_CONFIG_NAME, GRANDSEARCH_KEY_ENABLE_APP_SEARCH).toBool();
}

bool GrandSearchConfig::setAppSearchEnabled(bool enabled)
{
    return setValue(GRANDSEARCH_CONFIG_NAME, GRANDSEARCH_KEY_ENABLE_APP_SEARCH, enabled);
}

bool GrandSearchConfig::isAppStoreSearchEnabled() const
{
    return value(GRANDSEARCH_CONFIG_NAME, GRANDSEARCH_KEY_ENABLE_APPSTORE_SEARCH).toBool();
}

bool GrandSearchConfig::setAppStoreSearchEnabled(bool enabled)
{
    return setValue(GRANDSEARCH_CONFIG_NAME, GRANDSEARCH_KEY_ENABLE_APPSTORE_SEARCH, enabled);
}

bool GrandSearchConfig::isWebSearchEnabled() const
{
    return value(GRANDSEARCH_CONFIG_NAME, GRANDSEARCH_KEY_ENABLE_WEB_SEARCH).toBool();
}

bool GrandSearchConfig::setWebSearchEnabled(bool enabled)
{
    return setValue(GRANDSEARCH_CONFIG_NAME, GRANDSEARCH_KEY_ENABLE_WEB_SEARCH, enabled);
}

bool GrandSearchConfig::isSemanticSearchEnabled() const
{
    return value(GRANDSEARCH_CONFIG_NAME, GRANDSEARCH_KEY_ENABLE_SEMANTIC_SEARCH).toBool();
}

bool GrandSearchConfig::setSemanticSearchEnabled(bool enabled)
{
    return setValue(GRANDSEARCH_CONFIG_NAME, GRANDSEARCH_KEY_ENABLE_SEMANTIC_SEARCH, enabled);
}

bool GrandSearchConfig::isTailerShowParentDir() const
{
    return value(GRANDSEARCH_CONFIG_NAME, GRANDSEARCH_KEY_TAILER_SHOW_PARENT_DIR).toBool();
}

bool GrandSearchConfig::setTailerShowParentDir(bool enabled)
{
    return setValue(GRANDSEARCH_CONFIG_NAME, GRANDSEARCH_KEY_TAILER_SHOW_PARENT_DIR, enabled);
}

bool GrandSearchConfig::isBestMatchEnabled() const
{
    return value(GRANDSEARCH_CONFIG_NAME, GRANDSEARCH_KEY_ENABLE_BEST_MATCH).toBool();
}

bool GrandSearchConfig::setBestMatchEnabled(bool enabled)
{
    return setValue(GRANDSEARCH_CONFIG_NAME, GRANDSEARCH_KEY_ENABLE_BEST_MATCH, enabled);
}

int GrandSearchConfig::bestMatchFirstItemLimit() const
{
    return value(GRANDSEARCH_CONFIG_NAME, GRANDSEARCH_KEY_BEST_MATCH_FIRST_ITEM_LIMIT).toInt();
}

bool GrandSearchConfig::setBestMatchFirstItemLimit(int limit)
{
    return setValue(GRANDSEARCH_CONFIG_NAME, GRANDSEARCH_KEY_BEST_MATCH_FIRST_ITEM_LIMIT, limit);
}

int GrandSearchConfig::bestMatchFirstWaitTime() const
{
    return value(GRANDSEARCH_CONFIG_NAME, GRANDSEARCH_KEY_BEST_MATCH_FIRST_WAIT_TIME).toInt();
}

bool GrandSearchConfig::setBestMatchFirstWaitTime(int waitTime)
{
    return setValue(GRANDSEARCH_CONFIG_NAME, GRANDSEARCH_KEY_BEST_MATCH_FIRST_WAIT_TIME, waitTime);
}

int GrandSearchConfig::bestMatchMaxCount() const
{
    return value(GRANDSEARCH_CONFIG_NAME, GRANDSEARCH_KEY_BEST_MATCH_MAX_COUNT).toInt();
}

bool GrandSearchConfig::setBestMatchMaxCount(int maxCount)
{
    return setValue(GRANDSEARCH_CONFIG_NAME, GRANDSEARCH_KEY_BEST_MATCH_MAX_COUNT, maxCount);
}

bool GrandSearchConfig::isExperiencePlanEnabled() const
{
    return value(GRANDSEARCH_CONFIG_NAME, GRANDSEARCH_KEY_ENABLE_EXPERIENCE_PLAN).toBool();
}

bool GrandSearchConfig::setExperiencePlanEnabled(bool enabled)
{
    return setValue(GRANDSEARCH_CONFIG_NAME, GRANDSEARCH_KEY_ENABLE_EXPERIENCE_PLAN, enabled);
}

bool GrandSearchConfig::isAuthPromptDismissed() const
{
    return value(GRANDSEARCH_CONFIG_NAME, GRANDSEARCH_KEY_AUTH_PROMPT_DISMISSED).toBool();
}

bool GrandSearchConfig::setAuthPromptDismissed(bool dismissed)
{
    return setValue(GRANDSEARCH_CONFIG_NAME, GRANDSEARCH_KEY_AUTH_PROMPT_DISMISSED, dismissed);
}

QString GrandSearchConfig::defaultSearchEngine() const
{
    return value(GRANDSEARCH_CONFIG_NAME, GRANDSEARCH_KEY_DEFAULT_SEARCH_ENGINE).toString();
}

bool GrandSearchConfig::setDefaultSearchEngine(const QString &engine)
{
    return setValue(GRANDSEARCH_CONFIG_NAME, GRANDSEARCH_KEY_DEFAULT_SEARCH_ENGINE, engine);
}

QString GrandSearchConfig::customSearchEngineUrl() const
{
    return value(GRANDSEARCH_CONFIG_NAME, GRANDSEARCH_KEY_CUSTOM_SEARCH_ENGINE_URL).toString();
}

bool GrandSearchConfig::setCustomSearchEngineUrl(const QString &url)
{
    return setValue(GRANDSEARCH_CONFIG_NAME, GRANDSEARCH_KEY_CUSTOM_SEARCH_ENGINE_URL, url);
}

bool GrandSearchConfig::isFileIndexSearchEnabled() const
{
    return value(GRANDSEARCH_FILE_MANAGER_SEARCH_CONFIG_NAME, GRANDSEARCH_FM_KEY_ENABLE_FILE_INDEX_SEARCH).toBool();
}

bool GrandSearchConfig::setFileIndexSearchEnabled(bool enabled)
{
    return setValue(GRANDSEARCH_FILE_MANAGER_SEARCH_CONFIG_NAME,
                    GRANDSEARCH_FM_KEY_ENABLE_FILE_INDEX_SEARCH, enabled);
}

bool GrandSearchConfig::isFullTextSearchEnabled() const
{
    return value(GRANDSEARCH_FILE_MANAGER_SEARCH_CONFIG_NAME, GRANDSEARCH_FM_KEY_ENABLE_FULL_TEXT_SEARCH).toBool();
}

bool GrandSearchConfig::setFullTextSearchEnabled(bool enabled)
{
    return setValue(GRANDSEARCH_FILE_MANAGER_SEARCH_CONFIG_NAME,
                    GRANDSEARCH_FM_KEY_ENABLE_FULL_TEXT_SEARCH, enabled);
}

bool GrandSearchConfig::isOcrTextSearchEnabled() const
{
    return value(GRANDSEARCH_FILE_MANAGER_SEARCH_CONFIG_NAME, GRANDSEARCH_FM_KEY_ENABLE_OCR_TEXT_SEARCH).toBool();
}

bool GrandSearchConfig::setOcrTextSearchEnabled(bool enabled)
{
    return setValue(GRANDSEARCH_FILE_MANAGER_SEARCH_CONFIG_NAME,
                    GRANDSEARCH_FM_KEY_ENABLE_OCR_TEXT_SEARCH, enabled);
}

bool GrandSearchConfig::setValue(const QString &config, const QString &key, const QVariant &value)
{
    Dtk::Core::DConfig *dcfg = nullptr;
    {
        QReadLocker locker(&m_lock);
        auto it = m_configs.constFind(config);
        if (it == m_configs.cend() || !it->valid || !it->dconfig) {
            qCWarning(logGrandSearchConfig) << "Cannot set value, config is unavailable:" << config << key;
            return false;
        }
        dcfg = it->dconfig;
    }

    if (dcfg->isReadOnly(key)) {
        qCWarning(logGrandSearchConfig) << "Config key is read-only:" << config << key;
        return false;
    }

    // Call into DConfig without holding the cache lock: DConfig may emit
    // valueChanged synchronously, and onDConfigValueChanged also takes the lock.
    dcfg->setValue(key, value);

    bool changed = false;
    {
        QWriteLocker locker(&m_lock);
        auto it = m_configs.find(config);
        if (it != m_configs.end() && it->valid) {
            const QVariant oldValue = it->cache.value(key);
            if (!it->cache.contains(key) || oldValue != value) {
                it->cache.insert(key, value);
                changed = true;
            }
        }
    }

    if (changed)
        Q_EMIT valueChanged(config, key);

    return true;
}

bool GrandSearchConfig::isReadOnly(const QString &config, const QString &key) const
{
    Dtk::Core::DConfig *dcfg = nullptr;
    {
        QReadLocker locker(&m_lock);
        auto it = m_configs.constFind(config);
        if (it == m_configs.cend() || !it->valid || !it->dconfig)
            return false;
        dcfg = it->dconfig;
    }

    return dcfg->isReadOnly(key);
}

bool GrandSearchConfig::isDefaultValue(const QString &config, const QString &key) const
{
    Dtk::Core::DConfig *dcfg = nullptr;
    {
        QReadLocker locker(&m_lock);
        auto it = m_configs.constFind(config);
        if (it == m_configs.cend() || !it->valid || !it->dconfig)
            return true;
        dcfg = it->dconfig;
    }

    return dcfg->isDefaultValue(key);
}

void GrandSearchConfig::onDConfigValueChanged(const QString &config, const QString &key)
{
    Dtk::Core::DConfig *dcfg = nullptr;
    {
        QReadLocker locker(&m_lock);
        auto it = m_configs.constFind(config);
        if (it == m_configs.cend() || !it->valid || !it->dconfig)
            return;
        dcfg = it->dconfig;
    }

    const QVariant newValue = dcfg->value(key);

    bool changed = false;
    {
        QWriteLocker locker(&m_lock);
        auto it = m_configs.find(config);
        if (it == m_configs.end() || !it->valid)
            return;

        if (!it->cache.contains(key) || it->cache.value(key) != newValue) {
            it->cache.insert(key, newValue);
            changed = true;
        }
    }

    if (changed)
        Q_EMIT valueChanged(config, key);
}
