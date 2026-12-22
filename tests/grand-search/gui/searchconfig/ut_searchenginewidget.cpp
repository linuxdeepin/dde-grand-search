// SPDX-FileCopyrightText: 2022 - 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "gui/searchconfig/searchenginewidget.h"
#include "global/grandsearchconfig.h"
#include "global/searchhelper.h"
#include "gui/searchconfig/comboboxwidget/comboboxwidget.h"
#include "global/searchconfigdefine.h"
#include "global/searchengineutils.h"

#include "stubext.h"

#include <gtest/gtest.h>

using namespace testing;
using namespace GrandSearch;

TEST(SearchEngineWidgetTest, constructor)
{
    stub_ext::StubExt stu;

    bool language(true);
    stu.set_lamda(&SearchHelper::isSimplifiedChinese, [&]() {
        return language;
    });

    SearchEngineWidget *w = new SearchEngineWidget;
    EXPECT_TRUE(w);
    EXPECT_TRUE(w->m_mainLayout);
    EXPECT_TRUE(w->m_groupLabel);
    EXPECT_TRUE(w->m_contentLabel);
    EXPECT_TRUE(w->m_comboboxWidget);
    EXPECT_FALSE(w->m_engineKeys.isEmpty());

    language = false;
    SearchEngineWidget *w1 = new SearchEngineWidget;
    EXPECT_TRUE(w1);
    EXPECT_TRUE(w1->m_mainLayout);
    EXPECT_TRUE(w1->m_groupLabel);
    EXPECT_TRUE(w1->m_contentLabel);
    EXPECT_TRUE(w1->m_comboboxWidget);
    EXPECT_FALSE(w1->m_engineKeys.isEmpty());

    delete w;
    delete w1;
}

TEST(SearchEngineWidgetTest, checkedChangedIndex)
{
    stub_ext::StubExt stu;

    bool setValueCalled = false;
    stu.set_lamda(&GrandSearchConfig::setValue,
                  [&](GrandSearchConfig *, const QString &, const QString &, const QVariant &) -> bool {
                      setValueCalled = true;
                      return true;
                  });

    bool language = true;
    stu.set_lamda(&SearchHelper::isSimplifiedChinese, [&]() {
        return language;
    });

    SearchEngineWidget searchEngineWidget;
    searchEngineWidget.checkedChangedIndex(0);
    EXPECT_TRUE(setValueCalled);

    setValueCalled = false;
    language = false;
    searchEngineWidget.checkedChangedIndex(1);
    EXPECT_TRUE(setValueCalled);
}

TEST(SearchEngineWidgetTest, customUrlValidation)
{
    EXPECT_TRUE(SearchEngineUtils::isValidCustomUrl("https://example.com/search?q=%0"));
    EXPECT_TRUE(SearchEngineUtils::isValidCustomUrl("HTTP://example.com/search?q=%0"));
    EXPECT_FALSE(SearchEngineUtils::isValidCustomUrl("ftp://example.com/search?q=%0"));
    EXPECT_FALSE(SearchEngineUtils::isValidCustomUrl("https://example.com/search?q=test"));
    EXPECT_FALSE(SearchEngineUtils::isValidCustomUrl(""));
}
