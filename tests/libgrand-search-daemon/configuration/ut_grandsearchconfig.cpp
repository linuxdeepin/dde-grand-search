// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "global/grandsearch_global.h"
#include "global/grandsearchconfig.h"
#include "global/searchconfigdefine.h"

#include <gtest/gtest.h>

GRANDSEARCH_USE_NAMESPACE

TEST(GrandSearchConfigTest, unknownConfigFallback)
{
    auto *config = GrandSearchConfig::instance();
    ASSERT_NE(config, nullptr);

    const QString unknown = QStringLiteral("org.deepin.dde.grand-search.unknown");
    EXPECT_FALSE(config->isValid(unknown));
    EXPECT_EQ(config->value(unknown, "key", 42), QVariant(42));
    EXPECT_EQ(config->value(unknown, "key", true), QVariant(true));
    EXPECT_EQ(config->value(unknown, "key", 7), QVariant(7));
    EXPECT_EQ(config->value(unknown, "key", "fallback"), QVariant("fallback"));
    EXPECT_FALSE(config->isReadOnly(unknown, "key"));
    EXPECT_TRUE(config->isDefaultValue(unknown, "key"));
    EXPECT_FALSE(config->setValue(unknown, "key", 1));
}

TEST(GrandSearchConfigTest, knownKeysUseSchemaDefaultsWhenAvailable)
{
    auto *config = GrandSearchConfig::instance();
    ASSERT_NE(config, nullptr);

    if (!config->isValid(GRANDSEARCH_CONFIG_NAME)) {
        // DConfig 不可用时由调用方通过 fallback 提供默认值
        EXPECT_EQ(config->value(GRANDSEARCH_CONFIG_NAME, GRANDSEARCH_KEY_ENABLE_FILE_SEARCH, true),
                  QVariant(true));
        return;
    }

    const QStringList keys{
        GRANDSEARCH_KEY_DEFAULT_SEARCH_ENGINE,
        GRANDSEARCH_KEY_CUSTOM_SEARCH_ENGINE_URL,
        GRANDSEARCH_KEY_ENABLE_FILE_SEARCH,
        GRANDSEARCH_KEY_ENABLE_FOLDER_SEARCH,
        GRANDSEARCH_KEY_ENABLE_DOCUMENT_SEARCH,
        GRANDSEARCH_KEY_ENABLE_VIDEO_SEARCH,
        GRANDSEARCH_KEY_ENABLE_AUDIO_SEARCH,
        GRANDSEARCH_KEY_ENABLE_PICTURE_SEARCH,
        GRANDSEARCH_KEY_ENABLE_SETTING_SEARCH,
        GRANDSEARCH_KEY_ENABLE_APP_SEARCH,
        GRANDSEARCH_KEY_ENABLE_APPSTORE_SEARCH,
        GRANDSEARCH_KEY_ENABLE_WEB_SEARCH,
        GRANDSEARCH_KEY_ENABLE_SEMANTIC_SEARCH,
        GRANDSEARCH_KEY_TAILER_SHOW_PARENT_DIR,
        GRANDSEARCH_KEY_ENABLE_BEST_MATCH,
        GRANDSEARCH_KEY_BEST_MATCH_FIRST_ITEM_LIMIT,
        GRANDSEARCH_KEY_BEST_MATCH_FIRST_WAIT_TIME,
        GRANDSEARCH_KEY_BEST_MATCH_MAX_COUNT,
        GRANDSEARCH_KEY_ENABLE_EXPERIENCE_PLAN,
        GRANDSEARCH_KEY_AUTH_PROMPT_DISMISSED
    };

    for (const QString &key : keys) {
        const QVariant value = config->value(GRANDSEARCH_CONFIG_NAME, key);
        EXPECT_TRUE(value.isValid()) << "missing default value for key:" << key.toStdString();
    }
}
