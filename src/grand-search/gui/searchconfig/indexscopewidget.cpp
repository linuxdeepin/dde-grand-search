// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "indexscopewidget.h"
#include "tipslabel.h"
#include "utils/utils.h"

#include <DGuiApplicationHelper>

#include <QHBoxLayout>
#include <QLoggingCategory>

Q_DECLARE_LOGGING_CATEGORY(logGrandSearch)

DWIDGET_USE_NAMESPACE
DGUI_USE_NAMESPACE
using namespace GrandSearch;

IndexScopeWidget::IndexScopeWidget(QWidget *parent)
    : RoundedBackground(parent)
{
    setTopRound(true);
    setBottomRound(true);

    m_mainLayout = new QVBoxLayout(this);
    m_mainLayout->setContentsMargins(10, 10, 10, 10);
    m_mainLayout->setSpacing(6);

    QHBoxLayout *titleLayout = new QHBoxLayout;
    titleLayout->setContentsMargins(0, 0, 0, 0);
    titleLayout->setSpacing(0);

    m_groupLabel = new QLabel(tr("Index scope"), this);
    m_groupLabel->setContentsMargins(0, 0, 0, 0);

    m_linkLabel = new QLabel(this);
    m_linkLabel->setTextFormat(Qt::RichText);
    m_linkLabel->setOpenExternalLinks(false);
    m_linkLabel->setCursor(Qt::PointingHandCursor);

    titleLayout->addWidget(m_groupLabel);
    titleLayout->addStretch();
    titleLayout->addWidget(m_linkLabel);

    m_contentLabel = new TipsLabel(
            tr("Included and excluded directories for indexing are set in the file manager "
               "and apply to both the file manager and grand search."), this);
    m_contentLabel->setWordWrap(true);

    m_mainLayout->addLayout(titleLayout);
    m_mainLayout->addWidget(m_contentLabel);

    connect(m_linkLabel, &QLabel::linkActivated, this, [](const QString &) {
        Utils::openFileManagerSearchSettings();
    });
    connect(DGuiApplicationHelper::instance(), &DGuiApplicationHelper::themeTypeChanged,
            this, &IndexScopeWidget::updateLinkStyle);

    updateLinkStyle();
}

IndexScopeWidget::~IndexScopeWidget()
{
}

void IndexScopeWidget::updateLinkStyle()
{
    const QString color = palette().color(QPalette::Highlight).name();
    m_linkLabel->setText(
            QStringLiteral("<a href=\"open-settings\" style=\"color:%1; text-decoration:none;\">%2 &gt;</a>")
                    .arg(color, tr("Go to settings").toHtmlEscaped()));
}
