// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "global/grandsearch_global.h"
#include "global/searchconfigdefine.h"
#include "global/searchengineutils.h"
#include "global/searchhelper.h"

#include "stubext.h"

#include <gtest/gtest.h>

using namespace testing;
GRANDSEARCH_USE_NAMESPACE

TEST(SearchEngineUtilsTest, presetEngines)
{
    const QStringList engines = SearchEngineUtils::presetEngines();
    EXPECT_EQ(engines.size(), 7);
    EXPECT_TRUE(engines.contains(GRANDSEARCH_WEB_SEARCHENGINE_BAIDU));
    EXPECT_TRUE(engines.contains(GRANDSEARCH_WEB_SEARCHENGINE_SOGOU));
    EXPECT_TRUE(engines.contains(GRANDSEARCH_WEB_SEARCHENGINE_360));
    EXPECT_TRUE(engines.contains(GRANDSEARCH_WEB_SEARCHENGINE_360AI));
    EXPECT_TRUE(engines.contains(GRANDSEARCH_WEB_SEARCHENGINE_GOOGLE));
    EXPECT_TRUE(engines.contains(GRANDSEARCH_WEB_SEARCHENGINE_YAHOO));
    EXPECT_TRUE(engines.contains(GRANDSEARCH_WEB_SEARCHENGINE_BING));
}

TEST(SearchEngineUtilsTest, engineValueValidation)
{
    EXPECT_TRUE(SearchEngineUtils::isValidEngineValue(""));
    EXPECT_TRUE(SearchEngineUtils::isValidEngineValue(GRANDSEARCH_WEB_SEARCHENGINE_GOOGLE));
    EXPECT_TRUE(SearchEngineUtils::isValidEngineValue(GRANDSEARCH_WEB_SEARCHENGINE_CUSTOM));
    EXPECT_FALSE(SearchEngineUtils::isValidEngineValue("UnknownEngine"));
    EXPECT_TRUE(SearchEngineUtils::isValidPresetEngine(GRANDSEARCH_WEB_SEARCHENGINE_BING));
    EXPECT_FALSE(SearchEngineUtils::isValidPresetEngine(GRANDSEARCH_WEB_SEARCHENGINE_CUSTOM));
}

TEST(SearchEngineUtilsTest, customUrlValidation)
{
    EXPECT_TRUE(SearchEngineUtils::isValidCustomUrl("https://example.com/search?q=%0"));
    EXPECT_TRUE(SearchEngineUtils::isValidCustomUrl("http://example.com/search?q=%0"));
    EXPECT_TRUE(SearchEngineUtils::isValidCustomUrl("HTTPS://example.com/search?q=%0"));
    EXPECT_FALSE(SearchEngineUtils::isValidCustomUrl(""));
    EXPECT_FALSE(SearchEngineUtils::isValidCustomUrl("ftp://example.com/search?q=%0"));
    EXPECT_FALSE(SearchEngineUtils::isValidCustomUrl("https://example.com/search?q=test"));
    EXPECT_FALSE(SearchEngineUtils::isValidCustomUrl("javascript:alert(%0)"));
}

TEST(SearchEngineUtilsTest, resolveUrlTemplate)
{
    stub_ext::StubExt stu;
    bool zh = true;
    stu.set_lamda(&SearchHelper::isSimplifiedChinese, [&]() {
        return zh;
    });

    auto resolved = SearchEngineUtils::resolveUrlTemplate(
            GRANDSEARCH_WEB_SEARCHENGINE_BING, QString());
    EXPECT_FALSE(resolved.fallback);
    EXPECT_TRUE(resolved.urlTemplate.contains("%0"));
    EXPECT_TRUE(resolved.urlTemplate.contains("bing.com"));

    // 空串回退语言默认
    resolved = SearchEngineUtils::resolveUrlTemplate(QString(), QString());
    EXPECT_TRUE(resolved.fallback);
    EXPECT_TRUE(resolved.urlTemplate.contains("baidu.com"));

    zh = false;
    resolved = SearchEngineUtils::resolveUrlTemplate("Unknown", QString());
    EXPECT_TRUE(resolved.fallback);
    EXPECT_TRUE(resolved.urlTemplate.contains("google.com"));

    // 非法自定义地址回退语言默认
    resolved = SearchEngineUtils::resolveUrlTemplate(
            GRANDSEARCH_WEB_SEARCHENGINE_CUSTOM, "file:///tmp/%0");
    EXPECT_TRUE(resolved.fallback);
    EXPECT_TRUE(resolved.urlTemplate.contains("google.com"));

    resolved = SearchEngineUtils::resolveUrlTemplate(
            GRANDSEARCH_WEB_SEARCHENGINE_CUSTOM, "https://example.com/?q=%0");
    EXPECT_FALSE(resolved.fallback);
    EXPECT_EQ(resolved.urlTemplate, QString("https://example.com/?q=%0"));
}
