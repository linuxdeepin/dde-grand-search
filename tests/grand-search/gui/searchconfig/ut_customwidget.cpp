// SPDX-FileCopyrightText: 2022 - 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "gui/searchconfig/customwidget.h"

#include "stubext.h"

#include <gtest/gtest.h>

using namespace testing;
using namespace GrandSearch;

TEST(CustomWidgetTest, constructor)
{
    CustomWidget *w = new CustomWidget;

    EXPECT_TRUE(w);
    EXPECT_TRUE(w->m_mainLayout);
    EXPECT_TRUE(w->m_groupLabel);
    EXPECT_TRUE(w->m_searchPlanWidget);
    EXPECT_TRUE(w->m_tailerWidget);
    EXPECT_TRUE(w->m_bestMatchWidget);
    EXPECT_TRUE(w->m_searchEngineWidget);
    EXPECT_TRUE(w->m_innerLayout);

    delete w;
}
