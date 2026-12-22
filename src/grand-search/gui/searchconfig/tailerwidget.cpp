// SPDX-FileCopyrightText: 2022 - 2026 UnionTech Software Technology Co., Ltd.
#include "configchangedebouncer.h"
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "tailerwidget.h"
#include "global/grandsearchconfig.h"
#include "global/searchconfigdefine.h"
#include "tipslabel.h"

#include <DFontSizeManager>
#include <DDialog>

#include <QSignalBlocker>

using namespace GrandSearch;
DWIDGET_USE_NAMESPACE

TailerWidget::TailerWidget(QWidget *parent)
    : DWidget(parent)
{
    m_refresher = new ConfigChangeDebouncer(this, [this]() { refreshFromConfig(); });

    m_groupLabel = new QLabel(tr("Tailer settings"), this);
    m_groupLabel->adjustSize();
    m_groupLabel->setContentsMargins(0, 0, 0, 0);

    m_mainLayout = new QVBoxLayout(this);
    m_mainLayout->setSpacing(0);
    m_mainLayout->setContentsMargins(0, 0, 0, 0);
    m_mainLayout->addWidget(m_groupLabel);
    m_mainLayout->addSpacerItem(new QSpacerItem(10, 4));

    QString content = tr("It is displayed at the end of search results for better "
                         "identification and distinction of items with duplicate names.");

    m_contentLabel = new TipsLabel(content, this);
    m_contentLabel->setWordWrap(true);
    m_mainLayout->addWidget(m_contentLabel);
    m_mainLayout->addSpacerItem(new QSpacerItem(10, 10));

    auto *config = GrandSearchConfig::instance();
    m_checkBoxWidget = new CheckBoxWidget(this);
    m_checkBoxWidget->addCheckBox(tr("Parent directory"), config->isTailerShowParentDir());
    m_mainLayout->addWidget(m_checkBoxWidget);

    connect(m_checkBoxWidget, &CheckBoxWidget::checkedChanged, this, &TailerWidget::onCheckBoxStateChanged);
    connect(config, &GrandSearchConfig::valueChanged, this, &TailerWidget::onConfigChanged);
}

TailerWidget::~TailerWidget()
{
}

void TailerWidget::onCheckBoxStateChanged(int index, bool checked)
{
    if (index == ParentDirectory) {
        GrandSearchConfig::instance()->setTailerShowParentDir(checked);
    }
}

void TailerWidget::onConfigChanged(const QString &config, const QString &key)
{
    if (config != QLatin1String(GRANDSEARCH_CONFIG_NAME))
        return;
    if (key != QLatin1String(GRANDSEARCH_KEY_TAILER_SHOW_PARENT_DIR))
        return;

    if (m_refresher)
        m_refresher->trigger();
}


void TailerWidget::refreshFromConfig()
{
    const bool checked = GrandSearchConfig::instance()->isTailerShowParentDir();
    QSignalBlocker blocker(m_checkBoxWidget);
    m_checkBoxWidget->setCheckBoxChecked(ParentDirectory, checked);
}
