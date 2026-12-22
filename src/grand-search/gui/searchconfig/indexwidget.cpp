// SPDX-FileCopyrightText: 2022 - 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "indexwidget.h"
#include "indexscopewidget.h"
#include "semanticsearchwidget.h"

#include <DFontSizeManager>
#include <QLabel>
#include <QVBoxLayout>
#include <QLoggingCategory>

Q_DECLARE_LOGGING_CATEGORY(logGrandSearch)

DWIDGET_USE_NAMESPACE

using namespace GrandSearch;

IndexWidget::IndexWidget(QWidget *parent)
    : DWidget(parent)
{
    qCDebug(logGrandSearch) << "Creating IndexWidget";

    m_mainLayout = new QVBoxLayout(this);
    m_mainLayout->setContentsMargins(0, 0, 0, 0);
    m_mainLayout->setSpacing(10);

    m_semanticSearchWidget = new SemanticSearchWidget(this);
    m_indexScopeWidget = new IndexScopeWidget(this);
    m_groupLabel = new QLabel(tr("Index"), this);
    DFontSizeManager::instance()->bind(m_groupLabel, DFontSizeManager::T5, QFont::Bold);

    m_mainLayout->addWidget(m_groupLabel);
    m_mainLayout->addWidget(m_semanticSearchWidget);
    m_mainLayout->addWidget(m_indexScopeWidget);

    qCDebug(logGrandSearch) << "IndexWidget created successfully";
}

IndexWidget::~IndexWidget()
{
    qCDebug(logGrandSearch) << "Destroying IndexWidget";
}
