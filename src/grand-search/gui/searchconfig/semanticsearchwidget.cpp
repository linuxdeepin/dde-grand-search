// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
#include "configchangedebouncer.h"
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "semanticsearchwidget.h"
#include "tipslabel.h"
#include "global/searchconfigdefine.h"
#include "global/grandsearchconfig.h"

#include <QSignalBlocker>
#include <QVBoxLayout>
#include <QLoggingCategory>

Q_DECLARE_LOGGING_CATEGORY(logGrandSearch)

DWIDGET_USE_NAMESPACE
using namespace GrandSearch;

SemanticSearchWidget::SemanticSearchWidget(QWidget *parent)
    : RoundedBackground(parent)
{
    setTopRound(true);
    setBottomRound(true);

    m_refresher = new ConfigChangeDebouncer(this, [this]() { refreshFromConfig(); });

    initUi();
    initConnect();
}

SemanticSearchWidget::~SemanticSearchWidget()
{
}

void SemanticSearchWidget::initUi()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(4);

    // 智能搜索开关
    QHBoxLayout *switchLayout = new QHBoxLayout;
    switchLayout->setContentsMargins(0, 0, 0, 0);
    QLabel *groupLabel = new QLabel(tr("Smart search"), this);
    m_switchBtn = new DSwitchButton(this);
    switchLayout->addWidget(groupLabel, 1);
    switchLayout->addWidget(m_switchBtn);

    // 从配置加载初始状态：语义搜索开关需同时满足自身配置和文件索引 DConfig 开启
    bool semanticEnabled = GrandSearchConfig::instance()->isSemanticSearchEnabled();
    bool fileIndexEnabled = GrandSearchConfig::instance()->isFileIndexSearchEnabled();
    m_switchBtn->setChecked(semanticEnabled && fileIndexEnabled);

    // 描述信息
    TipsLabel *tipsLabel = new TipsLabel(tr("When enabled, natural language search is supported in grand search, e.g., "
                                            "\"PPT documents edited yesterday\".Using this feature requires "
                                            "file indexing to be enabled."), this);
    tipsLabel->setWordWrap(true);

    mainLayout->addLayout(switchLayout);
    mainLayout->addWidget(tipsLabel);
}

void SemanticSearchWidget::initConnect()
{
    connect(m_switchBtn, &DSwitchButton::checkedChanged, this, &SemanticSearchWidget::onSwitchToggled);
    connect(GrandSearchConfig::instance(), &GrandSearchConfig::valueChanged,
            this, &SemanticSearchWidget::onConfigChanged);
}

void SemanticSearchWidget::onSwitchToggled(bool checked)
{
    qCDebug(logGrandSearch) << "Smart search configuration changed - Enabled:" << checked;
    auto *config = GrandSearchConfig::instance();
    config->setSemanticSearchEnabled(checked);

    // 开启智能搜索时需同时开启文件索引；关闭时不操作文件索引配置
    if (checked) {
        config->setFileIndexSearchEnabled(true);
    }
}

void SemanticSearchWidget::onConfigChanged(const QString &config, const QString &key)
{
    if (config == QLatin1String(GRANDSEARCH_CONFIG_NAME)
        && key == QLatin1String(GRANDSEARCH_KEY_ENABLE_SEMANTIC_SEARCH)) {
        if (m_refresher)
        m_refresher->trigger();
    } else if (config == QLatin1String(GRANDSEARCH_FILE_MANAGER_SEARCH_CONFIG_NAME)
               && key == QLatin1String(GRANDSEARCH_FM_KEY_ENABLE_FILE_INDEX_SEARCH)) {
        if (m_refresher)
        m_refresher->trigger();
    }
}


void SemanticSearchWidget::refreshFromConfig()
{
    auto *config = GrandSearchConfig::instance();
    bool semanticEnabled = config->isSemanticSearchEnabled();
    bool fileIndexEnabled = config->isFileIndexSearchEnabled();

    // 文件名索引被关闭时，同步关闭语义搜索开关（并持久化自身配置），沿用既有行为
    if (!fileIndexEnabled && m_switchBtn->isChecked()) {
        qCDebug(logGrandSearch) << "File index search disabled, unchecking smart search switch";
        m_switchBtn->setChecked(false);
        return;
    }

    const bool shouldChecked = semanticEnabled && fileIndexEnabled;
    if (m_switchBtn->isChecked() != shouldChecked) {
        QSignalBlocker blocker(m_switchBtn);
        m_switchBtn->setChecked(shouldChecked);
    }
}
