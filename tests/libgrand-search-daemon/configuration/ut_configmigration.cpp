// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "global/grandsearch_global.h"
#include "global/grandsearchconfig.h"
#include "global/configmigration.h"
#include "global/searchconfigdefine.h"

#include "stubext.h"

#include <gtest/gtest.h>

#include <QDir>
#include <QFileInfo>
#include <QMap>
#include <QSettings>
#include <QTemporaryDir>

GRANDSEARCH_USE_NAMESPACE

namespace {

struct EnvGuard
{
    QByteArray configHome;
    QByteArray cacheHome;
    bool hadConfigHome = false;
    bool hadCacheHome = false;

    EnvGuard()
    {
        hadConfigHome = qEnvironmentVariableIsSet("XDG_CONFIG_HOME");
        hadCacheHome = qEnvironmentVariableIsSet("XDG_CACHE_HOME");
        if (hadConfigHome)
            configHome = qgetenv("XDG_CONFIG_HOME");
        if (hadCacheHome)
            cacheHome = qgetenv("XDG_CACHE_HOME");
    }

    ~EnvGuard()
    {
        if (hadConfigHome)
            qputenv("XDG_CONFIG_HOME", configHome);
        else
            qunsetenv("XDG_CONFIG_HOME");
        if (hadCacheHome)
            qputenv("XDG_CACHE_HOME", cacheHome);
        else
            qunsetenv("XDG_CACHE_HOME");
    }
};

QString setupLegacyConfig(const QTemporaryDir &tmp, const QString &engine, const QString &customUrl)
{
    const QString configHome = tmp.path() + "/config";
    const QString cacheHome = tmp.path() + "/cache";
    qputenv("XDG_CONFIG_HOME", configHome.toUtf8());
    qputenv("XDG_CACHE_HOME", cacheHome.toUtf8());

    const QString legacyDir = configHome + "/deepin/" + GRANDSEARCH_DAEMON_NAME;
    QDir().mkpath(legacyDir);
    const QString legacyPath = legacyDir + "/" + GRANDSEARCH_DAEMON_NAME + ".conf";

    QSettings settings(legacyPath, QSettings::IniFormat);
    settings.beginGroup("Search_Group");
    settings.setValue("com.deepin.dde-grand-search.group.files", false);
    settings.setValue("com.deepin.dde-grand-search.group.web", false);
    settings.endGroup();

    settings.beginGroup("Semantic_Group");
    settings.setValue("semantic.enabled", false);
    settings.endGroup();

    settings.beginGroup("Tailer_File_Group");
    settings.setValue("tailer.file.parentDir", true);
    settings.endGroup();

    settings.beginGroup("Custom_Group");
    settings.setValue("custom.bestMatch", false);
    settings.setValue("custom.bestMatch.firstItemLimit", 12);
    settings.endGroup();

    settings.beginGroup("Plan_Group");
    settings.setValue("plan.experience", true);
    settings.endGroup();

    settings.beginGroup("AuthPrompt_Group");
    settings.setValue("authPrompt.dismissed", true);
    settings.endGroup();

    settings.beginGroup("Web_Group");
    if (!engine.isNull())
        settings.setValue("web.searchEngine", engine);
    if (!customUrl.isNull()) {
        const QString encoded = QString::fromUtf8(customUrl.toUtf8().toBase64());
        settings.setValue("web.searchEngine.customAddr", encoded);
    }
    settings.endGroup();

    settings.beginGroup("Blacklist_Group");
    settings.setValue("Blacklist.path", QStringList{ QString::fromLatin1(QByteArray("/tmp/test").toBase64()) });
    settings.endGroup();

    settings.sync();
    return legacyPath;
}

}   // namespace

TEST(ConfigMigrationTest, migratesLegacyConfigOnce)
{
    QTemporaryDir tmp;
    ASSERT_TRUE(tmp.isValid());
    EnvGuard envGuard;

    const QString legacyPath = setupLegacyConfig(tmp, "Custom", "https://example.com/?q=%0");
    ASSERT_TRUE(QFileInfo::exists(legacyPath));

    stub_ext::StubExt st;
    st.set_lamda(&GrandSearchConfig::isValid,
                 [](GrandSearchConfig *, const QString &) -> bool { return true; });
    st.set_lamda(&GrandSearchConfig::isDefaultValue,
                 [](GrandSearchConfig *, const QString &, const QString &) -> bool { return true; });
    st.set_lamda(&GrandSearchConfig::isReadOnly,
                 [](GrandSearchConfig *, const QString &, const QString &) -> bool { return false; });

    QMap<QString, QVariant> storedValues;
    st.set_lamda(&GrandSearchConfig::setValue,
                 [&storedValues](GrandSearchConfig *, const QString &, const QString &key, const QVariant &value) -> bool {
                     storedValues.insert(key, value);
                     return true;
                 });

    ASSERT_TRUE(migrateLegacyConfig());

    EXPECT_TRUE(storedValues.contains(GRANDSEARCH_KEY_ENABLE_FILE_SEARCH));
    EXPECT_FALSE(storedValues.value(GRANDSEARCH_KEY_ENABLE_FILE_SEARCH).toBool());
    EXPECT_FALSE(storedValues.value(GRANDSEARCH_KEY_ENABLE_WEB_SEARCH, QVariant(true)).toBool());
    EXPECT_FALSE(storedValues.value(GRANDSEARCH_KEY_ENABLE_SEMANTIC_SEARCH, QVariant(true)).toBool());
    EXPECT_TRUE(storedValues.value(GRANDSEARCH_KEY_TAILER_SHOW_PARENT_DIR, QVariant(false)).toBool());
    EXPECT_FALSE(storedValues.value(GRANDSEARCH_KEY_ENABLE_BEST_MATCH, QVariant(true)).toBool());
    EXPECT_EQ(storedValues.value(GRANDSEARCH_KEY_BEST_MATCH_FIRST_ITEM_LIMIT, QVariant(0)).toInt(), 12);
    EXPECT_TRUE(storedValues.value(GRANDSEARCH_KEY_ENABLE_EXPERIENCE_PLAN, QVariant(false)).toBool());
    EXPECT_TRUE(storedValues.value(GRANDSEARCH_KEY_AUTH_PROMPT_DISMISSED, QVariant(false)).toBool());
    EXPECT_EQ(storedValues.value(GRANDSEARCH_KEY_DEFAULT_SEARCH_ENGINE).toString(), QString("Custom"));
    EXPECT_EQ(storedValues.value(GRANDSEARCH_KEY_CUSTOM_SEARCH_ENGINE_URL).toString(),
              QString("https://example.com/?q=%0"));
    EXPECT_FALSE(storedValues.keys().contains("Blacklist.path"));

    const QString markerPath = QFileInfo(legacyPath).absolutePath() + "/.dconfig-migrated";
    EXPECT_TRUE(QFileInfo::exists(markerPath));

    const int migratedCount = storedValues.size();
    ASSERT_TRUE(migrateLegacyConfig());
    EXPECT_EQ(storedValues.size(), migratedCount);
}

TEST(ConfigMigrationTest, skipsEnginePairWhenTargetNotDefault)
{
    QTemporaryDir tmp;
    ASSERT_TRUE(tmp.isValid());
    EnvGuard envGuard;

    setupLegacyConfig(tmp, "Baidu", "https://example.com/?q=%0");

    stub_ext::StubExt st;
    st.set_lamda(&GrandSearchConfig::isValid,
                 [](GrandSearchConfig *, const QString &) -> bool { return true; });
    st.set_lamda(&GrandSearchConfig::isDefaultValue,
                 [](GrandSearchConfig *, const QString &, const QString &key) -> bool {
                     return key != QLatin1String(GRANDSEARCH_KEY_CUSTOM_SEARCH_ENGINE_URL);
                 });
    st.set_lamda(&GrandSearchConfig::isReadOnly,
                 [](GrandSearchConfig *, const QString &, const QString &) -> bool { return false; });

    QMap<QString, QVariant> storedValues;
    st.set_lamda(&GrandSearchConfig::setValue,
                 [&storedValues](GrandSearchConfig *, const QString &, const QString &key, const QVariant &value) -> bool {
                     storedValues.insert(key, value);
                     return true;
                 });

    ASSERT_TRUE(migrateLegacyConfig());

    EXPECT_FALSE(storedValues.contains(GRANDSEARCH_KEY_DEFAULT_SEARCH_ENGINE));
    EXPECT_FALSE(storedValues.contains(GRANDSEARCH_KEY_CUSTOM_SEARCH_ENGINE_URL));
}

TEST(ConfigMigrationTest, skipsInvalidLegacyCustomUrl)
{
    QTemporaryDir tmp;
    ASSERT_TRUE(tmp.isValid());
    EnvGuard envGuard;

    setupLegacyConfig(tmp, "Custom", "file:///tmp/%0");

    stub_ext::StubExt st;
    st.set_lamda(&GrandSearchConfig::isValid,
                 [](GrandSearchConfig *, const QString &) -> bool { return true; });
    st.set_lamda(&GrandSearchConfig::isDefaultValue,
                 [](GrandSearchConfig *, const QString &, const QString &) -> bool { return true; });
    st.set_lamda(&GrandSearchConfig::isReadOnly,
                 [](GrandSearchConfig *, const QString &, const QString &) -> bool { return false; });

    QMap<QString, QVariant> storedValues;
    st.set_lamda(&GrandSearchConfig::setValue,
                 [&storedValues](GrandSearchConfig *, const QString &, const QString &key, const QVariant &value) -> bool {
                     storedValues.insert(key, value);
                     return true;
                 });

    ASSERT_TRUE(migrateLegacyConfig());

    EXPECT_FALSE(storedValues.contains(GRANDSEARCH_KEY_DEFAULT_SEARCH_ENGINE));
    EXPECT_FALSE(storedValues.contains(GRANDSEARCH_KEY_CUSTOM_SEARCH_ENGINE_URL));
}
