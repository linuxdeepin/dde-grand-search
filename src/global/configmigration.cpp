// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "configmigration.h"
#include "grandsearchconfig.h"
#include "searchengineutils.h"
#include "global/builtinsearch.h"
#include "global/searchconfigdefine.h"

#include <QByteArray>
#include <QDir>
#include <QFileInfo>
#include <QLockFile>
#include <QSaveFile>
#include <QSettings>
#include <QStandardPaths>
#include <QLoggingCategory>

#include <functional>

Q_LOGGING_CATEGORY(logConfigMigration, "org.deepin.dde.GrandSearch.ConfigMigration")

using namespace GrandSearch;

namespace {

QString legacyConfigDir()
{
    const QString configDir = QStandardPaths::standardLocations(QStandardPaths::ConfigLocation).value(0);
    return configDir
            + "/" + QLatin1String("deepin")
            + "/" + QLatin1String(GRANDSEARCH_DAEMON_NAME);
}

QString legacyConfigFilePath()
{
    return legacyConfigDir() + "/" + QLatin1String(GRANDSEARCH_DAEMON_NAME) + ".conf";
}

QString migrationMarkerFilePath()
{
    return legacyConfigDir() + "/" + QLatin1String(".dconfig-migrated");
}

bool writeMigrationMarker(const QString &markerPath)
{
    if (!QDir().mkpath(QFileInfo(markerPath).absolutePath()))
        return false;
    QSaveFile file(markerPath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
        return false;
    file.write("1\n");
    return file.commit();
}

QString migrationLockFilePath()
{
    const QString cacheDir = QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation);
    return cacheDir + "/" + QLatin1String("deepin") + "/" + QLatin1String(GRANDSEARCH_NAME)
            + "/config-migration.lock";
}

bool readLegacyValue(QSettings &settings, const QString &group, const QString &key, QVariant &outValue)
{
    settings.beginGroup(group);
    const bool contains = settings.contains(key);
    if (contains)
        outValue = settings.value(key);
    settings.endGroup();
    return contains;
}

}   // namespace

bool GrandSearch::migrateLegacyConfig()
{
    auto *config = GrandSearchConfig::instance();
    if (!config->isValid(GRANDSEARCH_CONFIG_NAME)) {
        qCWarning(logConfigMigration) << "DConfig is unavailable, skip legacy config migration";
        return false;
    }

    const QString markerPath = migrationMarkerFilePath();
    if (QFileInfo::exists(markerPath)) {
        qCDebug(logConfigMigration) << "Legacy config migration already completed";
        return true;
    }

    const QString lockPath = migrationLockFilePath();
    QDir().mkpath(QFileInfo(lockPath).absolutePath());

    QLockFile lock(lockPath);
    if (!lock.tryLock(3000)) {
        qCWarning(logConfigMigration) << "Failed to acquire migration lock:" << lockPath;
        return false;
    }

    // Another process may have migrated while waiting for the lock.
    if (QFileInfo::exists(markerPath))
        return true;

    const QString legacyPath = legacyConfigFilePath();
    QFileInfo legacyFile(legacyPath);
    if (!legacyFile.exists()) {
        qCDebug(logConfigMigration) << "Legacy config file not found:" << legacyPath;
        return true;
    }

    qCInfo(logConfigMigration) << "Start legacy config migration, path:" << legacyPath;

    QSettings settings(legacyPath, QSettings::IniFormat);
    if (settings.status() != QSettings::NoError) {
        qCWarning(logConfigMigration) << "Failed to read legacy config file, status:" << settings.status();
        return false;
    }

    int migratedCount = 0;

    auto migrateItem = [&](const QString &group,
                           const QString &oldKey,
                           const QString &newKey,
                           const std::function<bool(const QVariant &, QVariant &)> &convert) {
        QVariant oldValue;
        if (!readLegacyValue(settings, group, oldKey, oldValue))
            return;

        if (!config->isDefaultValue(GRANDSEARCH_CONFIG_NAME, newKey)) {
            qCDebug(logConfigMigration) << "Skip migration, DConfig value is not default:" << newKey;
            return;
        }
        if (config->isReadOnly(GRANDSEARCH_CONFIG_NAME, newKey)) {
            qCDebug(logConfigMigration) << "Skip migration, DConfig key is read-only:" << newKey;
            return;
        }

        QVariant newValue;
        if (!convert(oldValue, newValue)) {
            qCWarning(logConfigMigration) << "Skip invalid legacy value, group:" << group
                                          << "key:" << oldKey;
            return;
        }

        if (config->setValue(GRANDSEARCH_CONFIG_NAME, newKey, newValue)) {
            ++migratedCount;
            qCDebug(logConfigMigration) << "Migrated legacy config:" << group << oldKey << "->" << newKey;
        }
    };

    auto convertBool = [](const QVariant &oldValue, QVariant &newValue) {
        newValue = oldValue.toBool();
        return true;
    };

    auto convertInt = [](const QVariant &oldValue, QVariant &newValue) {
        bool ok = false;
        const int val = oldValue.toInt(&ok);
        if (!ok)
            return false;
        newValue = val;
        return true;
    };

    auto convertSearchEngine = [](const QVariant &oldValue, QVariant &newValue) {
        const QString engine = oldValue.toString();
        if (!SearchEngineUtils::isValidEngineValue(engine))
            return false;
        newValue = engine;
        return true;
    };

    auto convertCustomUrl = [](const QVariant &oldValue, QVariant &newValue) {
        const QString encoded = oldValue.toString();
        if (encoded.isEmpty())
            return false;
        const QString decoded = QString::fromUtf8(QByteArray::fromBase64(encoded.toUtf8()));
        if (!SearchEngineUtils::isValidCustomUrl(decoded))
            return false;
        newValue = decoded.trimmed();
        return true;
    };

    struct MigrationRule {
        const char *group;
        const char *oldKey;
        const char *newKey;
    };

    const QList<MigrationRule> boolRules = {
        // 搜索范围
        { GRANDSEARCH_LEGACY_SEARCH_GROUP, GRANDSEARCH_GROUP_FILE, GRANDSEARCH_KEY_ENABLE_FILE_SEARCH },
        { GRANDSEARCH_LEGACY_SEARCH_GROUP, GRANDSEARCH_GROUP_FOLDER, GRANDSEARCH_KEY_ENABLE_FOLDER_SEARCH },
        { GRANDSEARCH_LEGACY_SEARCH_GROUP, GRANDSEARCH_GROUP_FILE_DOCUMNET, GRANDSEARCH_KEY_ENABLE_DOCUMENT_SEARCH },
        { GRANDSEARCH_LEGACY_SEARCH_GROUP, GRANDSEARCH_GROUP_FILE_VIDEO, GRANDSEARCH_KEY_ENABLE_VIDEO_SEARCH },
        { GRANDSEARCH_LEGACY_SEARCH_GROUP, GRANDSEARCH_GROUP_FILE_AUDIO, GRANDSEARCH_KEY_ENABLE_AUDIO_SEARCH },
        { GRANDSEARCH_LEGACY_SEARCH_GROUP, GRANDSEARCH_GROUP_FILE_PICTURE, GRANDSEARCH_KEY_ENABLE_PICTURE_SEARCH },
        { GRANDSEARCH_LEGACY_SEARCH_GROUP, GRANDSEARCH_GROUP_SETTING, GRANDSEARCH_KEY_ENABLE_SETTING_SEARCH },
        { GRANDSEARCH_LEGACY_SEARCH_GROUP, GRANDSEARCH_GROUP_APP, GRANDSEARCH_KEY_ENABLE_APP_SEARCH },
        { GRANDSEARCH_LEGACY_SEARCH_GROUP, GRANDSEARCH_GROUP_APPSTORE, GRANDSEARCH_KEY_ENABLE_APPSTORE_SEARCH },
        { GRANDSEARCH_LEGACY_SEARCH_GROUP, GRANDSEARCH_GROUP_WEB, GRANDSEARCH_KEY_ENABLE_WEB_SEARCH },
        // 智能搜索
        { GRANDSEARCH_LEGACY_SEMANTIC_GROUP, GRANDSEARCH_LEGACY_SEMANTIC_ENABLED, GRANDSEARCH_KEY_ENABLE_SEMANTIC_SEARCH },
        // 拖尾
        { GRANDSEARCH_LEGACY_TAILER_GROUP, GRANDSEARCH_LEGACY_TAILER_PARENTDIR, GRANDSEARCH_KEY_TAILER_SHOW_PARENT_DIR },
        // 最佳匹配开关
        { GRANDSEARCH_LEGACY_CUSTOM_GROUP, GRANDSEARCH_LEGACY_CUSTOM_BESTMATCH, GRANDSEARCH_KEY_ENABLE_BEST_MATCH },
        // 搜索体验计划
        { GRANDSEARCH_LEGACY_PLAN_GROUP, GRANDSEARCH_LEGACY_PLAN_EXPERIENCE, GRANDSEARCH_KEY_ENABLE_EXPERIENCE_PLAN },
        // 授权提示
        { GRANDSEARCH_LEGACY_AUTHPROMPT_GROUP, GRANDSEARCH_LEGACY_AUTHPROMPT_DISMISSED, GRANDSEARCH_KEY_AUTH_PROMPT_DISMISSED }
    };
    for (const MigrationRule &rule : boolRules)
        migrateItem(rule.group, rule.oldKey, rule.newKey, convertBool);

    const QList<MigrationRule> intRules = {
        // 最佳匹配阈值
        { GRANDSEARCH_LEGACY_CUSTOM_GROUP, GRANDSEARCH_LEGACY_CUSTOM_BESTMATCH_FIRSTITEMLIMIT,
          GRANDSEARCH_KEY_BEST_MATCH_FIRST_ITEM_LIMIT },
        { GRANDSEARCH_LEGACY_CUSTOM_GROUP, GRANDSEARCH_LEGACY_CUSTOM_BESTMATCH_FIRSTWAITTIME,
          GRANDSEARCH_KEY_BEST_MATCH_FIRST_WAIT_TIME },
        { GRANDSEARCH_LEGACY_CUSTOM_GROUP, GRANDSEARCH_LEGACY_CUSTOM_BESTMATCH_MAXCOUNT,
          GRANDSEARCH_KEY_BEST_MATCH_MAX_COUNT }
    };
    for (const MigrationRule &rule : intRules)
        migrateItem(rule.group, rule.oldKey, rule.newKey, convertInt);

    // 默认搜索引擎：两个键作为一对处理，避免半迁移导致引擎与 URL 不一致
    {
        QVariant oldEngine, oldUrl;
        const bool hasEngine = readLegacyValue(settings, GRANDSEARCH_LEGACY_WEB_GROUP,
                                               GRANDSEARCH_LEGACY_WEB_SEARCHENGINE, oldEngine);
        const bool hasUrl = readLegacyValue(settings, GRANDSEARCH_LEGACY_WEB_GROUP,
                                            GRANDSEARCH_LEGACY_WEB_SEARCHENGINE_CUSTOM_ADDR, oldUrl);
        if (hasEngine || hasUrl) {
            const bool targetDefault = config->isDefaultValue(GRANDSEARCH_CONFIG_NAME,
                                                              GRANDSEARCH_KEY_DEFAULT_SEARCH_ENGINE)
                    && config->isDefaultValue(GRANDSEARCH_CONFIG_NAME,
                                              GRANDSEARCH_KEY_CUSTOM_SEARCH_ENGINE_URL);
            const bool targetReadOnly = config->isReadOnly(GRANDSEARCH_CONFIG_NAME,
                                                           GRANDSEARCH_KEY_DEFAULT_SEARCH_ENGINE)
                    || config->isReadOnly(GRANDSEARCH_CONFIG_NAME,
                                          GRANDSEARCH_KEY_CUSTOM_SEARCH_ENGINE_URL);
            if (!targetDefault || targetReadOnly) {
                qCDebug(logConfigMigration) << "Skip search engine migration, DConfig pair is not default or read-only";
            } else {
                QVariant newEngine;
                const bool engineValid = hasEngine && convertSearchEngine(oldEngine, newEngine);
                if (hasEngine && !engineValid) {
                    qCWarning(logConfigMigration) << "Skip invalid legacy search engine value:"
                                                  << oldEngine.toString();
                }

                QVariant newUrl;
                const bool urlValid = hasUrl && convertCustomUrl(oldUrl, newUrl);
                if (hasUrl && !urlValid) {
                    qCWarning(logConfigMigration) << "Skip invalid legacy custom search engine URL";
                }

                const bool customWithoutUrl = (engineValid
                                               && newEngine.toString() == QLatin1String(GRANDSEARCH_WEB_SEARCHENGINE_CUSTOM)
                                               && !urlValid);
                if (customWithoutUrl) {
                    qCWarning(logConfigMigration) << "Skip search engine migration, Custom engine has no valid URL";
                } else {
                    if (engineValid && config->setValue(GRANDSEARCH_CONFIG_NAME,
                                                        GRANDSEARCH_KEY_DEFAULT_SEARCH_ENGINE, newEngine)) {
                        ++migratedCount;
                        qCDebug(logConfigMigration) << "Migrated legacy config:"
                                                    << GRANDSEARCH_LEGACY_WEB_SEARCHENGINE
                                                    << "->" << GRANDSEARCH_KEY_DEFAULT_SEARCH_ENGINE;
                    }
                    if (urlValid && config->setValue(GRANDSEARCH_CONFIG_NAME,
                                                     GRANDSEARCH_KEY_CUSTOM_SEARCH_ENGINE_URL, newUrl)) {
                        ++migratedCount;
                        qCDebug(logConfigMigration) << "Migrated legacy config:"
                                                    << GRANDSEARCH_LEGACY_WEB_SEARCHENGINE_CUSTOM_ADDR
                                                    << "->" << GRANDSEARCH_KEY_CUSTOM_SEARCH_ENGINE_URL;
                    }
                }
            }
        }
    }

    if (!writeMigrationMarker(markerPath)) {
        qCWarning(logConfigMigration) << "Failed to write migration marker:" << markerPath;
        return false;
    }

    qCInfo(logConfigMigration) << "Legacy config migration completed, migrated items:" << migratedCount;
    return true;
}
