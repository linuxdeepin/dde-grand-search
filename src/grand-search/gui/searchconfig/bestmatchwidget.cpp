// SPDX-FileCopyrightText: 2022 - 2026 UnionTech Software Technology Co., Ltd.
#include "configchangedebouncer.h"
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "bestmatchwidget.h"
#include "switchwidget/switchwidget.h"
#include "gui/datadefine.h"
#include "global/grandsearchconfig.h"
#include "utils/utils.h"
#include "global/builtinsearch.h"
#include "global/searchconfigdefine.h"

#include <DFontSizeManager>
#include <DGuiApplicationHelper>
#include <QSignalBlocker>
#include <QLoggingCategory>

Q_DECLARE_LOGGING_CATEGORY(logGrandSearch)

DWIDGET_USE_NAMESPACE
DGUI_USE_NAMESPACE
using namespace GrandSearch;

BestMatchWidget::BestMatchWidget(QWidget *parent)
    : DWidget(parent)
{
    qCDebug(logGrandSearch) << "Creating BestMatchWidget";

    m_refresher = new ConfigChangeDebouncer(this, [this]() { refreshFromConfig(); });

    m_groupLabel = new QLabel(tr("Best match"), this);
    m_groupLabel->adjustSize();

    m_mainLayout = new QVBoxLayout(this);
    m_mainLayout->setSpacing(10);
    m_mainLayout->setContentsMargins(0, 0, 0, 0);

    m_mainLayout->addWidget(m_groupLabel);

    m_groupName = {{GRANDSEARCH_KEY_ENABLE_BEST_MATCH, GroupName_Best}};

    QStringList displayOrder;
    displayOrder << GRANDSEARCH_KEY_ENABLE_BEST_MATCH;

    m_displayIcons << QStringLiteral("bestmatch");

    auto *config = GrandSearchConfig::instance();
    for (int i = 0; i < displayOrder.count(); ++i) {
        const QString &searchGroup = displayOrder.at(i);
        bool enable = config->isBestMatchEnabled();
        SwitchWidget *switchWidget = new SwitchWidget(this);
        switchWidget->setFixedSize(SWITCHWIDGETWIDTH, SWITCHWIDGETHEIGHT);
        switchWidget->setEnableBackground(true);
        switchWidget->setTitle(m_groupName.value(searchGroup));
        switchWidget->setChecked(enable);
        switchWidget->setProperty(GRANDSEARCH_CONFIG_KEY_PROPERTY, searchGroup);

        m_mainLayout->addWidget(switchWidget);
        m_switchWidgets.append(switchWidget);

        connect(switchWidget, &SwitchWidget::checkedChanged, this, &BestMatchWidget::onSwitchStateChanged);
    }

    connect(config, &GrandSearchConfig::valueChanged, this, &BestMatchWidget::onConfigChanged);

    setLayout(m_mainLayout);
    updateIcons();

    connect(DGuiApplicationHelper::instance(), &DGuiApplicationHelper::themeTypeChanged, this, &BestMatchWidget::updateIcons);

    qCDebug(logGrandSearch) << "BestMatchWidget created successfully";
}

BestMatchWidget::~BestMatchWidget()
{
    m_switchWidgets.clear();
}

void BestMatchWidget::onSwitchStateChanged(const bool checked)
{
    QObject *obj = sender();
    SwitchWidget *switchWidget = qobject_cast<SwitchWidget *>(obj);

    if (switchWidget) {
        QString key = switchWidget->property(GRANDSEARCH_CONFIG_KEY_PROPERTY).toString();
        qCDebug(logGrandSearch) << "Best match configuration changed - Key:" << key
                                << "Enabled:" << checked;
        GrandSearchConfig::instance()->setBestMatchEnabled(checked);
    }
}

void BestMatchWidget::onConfigChanged(const QString &config, const QString &key)
{
    if (config != QLatin1String(GRANDSEARCH_CONFIG_NAME))
        return;
    if (key != QLatin1String(GRANDSEARCH_KEY_ENABLE_BEST_MATCH))
        return;

    if (m_refresher)
        m_refresher->trigger();
}


void BestMatchWidget::refreshFromConfig()
{
    const bool enable = GrandSearchConfig::instance()->isBestMatchEnabled();
    for (SwitchWidget *switchWidget : m_switchWidgets) {
        if (!switchWidget)
            continue;
        if (switchWidget->checked() != enable) {
            QSignalBlocker blocker(switchWidget);
            switchWidget->setChecked(enable);
        }
    }
}

void BestMatchWidget::updateIcons()
{
    Q_ASSERT(m_switchWidgets.count() == m_displayIcons.count());

    for (int i = 0; i < m_switchWidgets.count(); ++i) {
        QString iconName = m_displayIcons.at(i);
        const auto &icon = QIcon::fromTheme(iconName);

        auto switchWidget = m_switchWidgets.at(i);
        Q_ASSERT(switchWidget);

        switchWidget->setIcon(icon, { SWITCHWIDGETICONSIZE, SWITCHWIDGETICONSIZE });
    }

    update();
}

