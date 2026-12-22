// SPDX-FileCopyrightText: 2021 - 2026 UnionTech Software Technology Co., Ltd.
#include "configchangedebouncer.h"
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "scopewidget.h"
#include "global/builtinsearch.h"
#include "global/searchconfigdefine.h"
#include "global/grandsearchconfig.h"
#include "switchwidget/switchwidget.h"
#include "gui/datadefine.h"
#include "utils/utils.h"

#include <DFontSizeManager>
#include <DGuiApplicationHelper>

#include <QLabel>
#include <QFont>
#include <QDir>
#include <QSettings>
#include <QSignalBlocker>
#include <QVBoxLayout>
#include <QLoggingCategory>

Q_DECLARE_LOGGING_CATEGORY(logGrandSearch)

DWIDGET_USE_NAMESPACE
using namespace GrandSearch;

ScopeWidget::ScopeWidget(QWidget *parent)
    : DWidget(parent)
{
    qCDebug(logGrandSearch) << "Creating ScopeWidget";

    m_refresher = new ConfigChangeDebouncer(this, [this]() { refreshFromConfig(); });

    m_groupLabel = new QLabel(tr("Search contents"), this);
    DFontSizeManager::instance()->bind(m_groupLabel, DFontSizeManager::T5, QFont::Bold);

    m_mainLayout = new QVBoxLayout(this);
    m_mainLayout->setSpacing(10);
    m_mainLayout->setContentsMargins(0, 0, 0, 0);

    m_mainLayout->addWidget(m_groupLabel);

    m_groupName = { {GRANDSEARCH_KEY_ENABLE_APP_SEARCH, GroupName_App}
                    , {GRANDSEARCH_KEY_ENABLE_APPSTORE_SEARCH, GroupName_AppStore}
                    , {GRANDSEARCH_KEY_ENABLE_SETTING_SEARCH, GroupName_Setting}
                    , {GRANDSEARCH_KEY_ENABLE_VIDEO_SEARCH, GroupName_Video}
                    , {GRANDSEARCH_KEY_ENABLE_AUDIO_SEARCH, GroupName_Audio}
                    , {GRANDSEARCH_KEY_ENABLE_PICTURE_SEARCH, GroupName_Picture}
                    , {GRANDSEARCH_KEY_ENABLE_DOCUMENT_SEARCH, GroupName_Document}
                    , {GRANDSEARCH_KEY_ENABLE_FOLDER_SEARCH, GroupName_Folder}
                    , {GRANDSEARCH_KEY_ENABLE_FILE_SEARCH, GroupName_File}
                    , {GRANDSEARCH_KEY_ENABLE_WEB_SEARCH, GroupName_Web}
                  };

    QStringList displayOrder;
    displayOrder << GRANDSEARCH_KEY_ENABLE_FILE_SEARCH
                 << GRANDSEARCH_KEY_ENABLE_FOLDER_SEARCH
                 << GRANDSEARCH_KEY_ENABLE_DOCUMENT_SEARCH
                 << GRANDSEARCH_KEY_ENABLE_APP_SEARCH
                 << GRANDSEARCH_KEY_ENABLE_APPSTORE_SEARCH
                 << GRANDSEARCH_KEY_ENABLE_SETTING_SEARCH
                 << GRANDSEARCH_KEY_ENABLE_VIDEO_SEARCH
                 << GRANDSEARCH_KEY_ENABLE_AUDIO_SEARCH
                 << GRANDSEARCH_KEY_ENABLE_PICTURE_SEARCH
                 << GRANDSEARCH_KEY_ENABLE_WEB_SEARCH;

    m_displayIcons = QStringList{"filesearch", "foldersearch", "documentsearch", "appsearch", "appstoresearch"
                             ,"settingsearch", "videosearch", "audiosearch", "picturesearch", "websearch"};

    // 如果控制中心提供的设置搜索插件不存在，则从配置界面删除
    if (!isValid(GRANDSEARCH_CLASS_SETTING_CONTROLCENTER)) {
        m_groupName.remove(GRANDSEARCH_KEY_ENABLE_SETTING_SEARCH);
        displayOrder.removeOne(GRANDSEARCH_KEY_ENABLE_SETTING_SEARCH);
        m_displayIcons.removeOne("settingsearch");
    }

    Q_ASSERT(displayOrder.count() == m_displayIcons.count());

    auto *config = GrandSearchConfig::instance();
    for (int i = 0; i < displayOrder.count(); ++i) {
        const QString &configKey = displayOrder.at(i);
        bool enable = config->value(GRANDSEARCH_CONFIG_NAME, configKey).toBool();
        SwitchWidget *switchWidget = new SwitchWidget(this);
        switchWidget->setFixedSize(SWITCHWIDGETWIDTH, SWITCHWIDGETHEIGHT);
        switchWidget->setEnableBackground(true);
        switchWidget->setTitle(m_groupName.value(configKey));
        switchWidget->setChecked(enable);
        switchWidget->setProperty(GRANDSEARCH_CONFIG_KEY_PROPERTY, configKey);

        m_mainLayout->addWidget(switchWidget);
        m_switchWidgets.append(switchWidget);

        connect(switchWidget, &SwitchWidget::checkedChanged, this, &ScopeWidget::onSwitchStateChanged);
    }

    connect(config, &GrandSearchConfig::valueChanged, this, &ScopeWidget::onConfigChanged);

    setLayout(m_mainLayout);
    updateIcons();

    connect(DGuiApplicationHelper::instance(), &DGuiApplicationHelper::themeTypeChanged, this, &ScopeWidget::updateIcons);

    qCDebug(logGrandSearch) << "ScopeWidget created with" << m_switchWidgets.size() << "search groups";
}

ScopeWidget::~ScopeWidget()
{
    m_switchWidgets.clear();
}

void ScopeWidget::onSwitchStateChanged(const bool checked)
{
    QObject *obj = sender();
    SwitchWidget *switchWidget = static_cast<SwitchWidget *>(obj);

    if (switchWidget) {
        QString key = switchWidget->property(GRANDSEARCH_CONFIG_KEY_PROPERTY).toString();
        qCDebug(logGrandSearch) << "Search group configuration changed - Key:" << key
                                << "Enabled:" << checked;
        GrandSearchConfig::instance()->setValue(GRANDSEARCH_CONFIG_NAME, key, checked);
    }
}

void ScopeWidget::onConfigChanged(const QString &config, const QString &key)
{
    if (config != QLatin1String(GRANDSEARCH_CONFIG_NAME))
        return;
    if (!m_groupName.contains(key))
        return;

    if (m_refresher)
        m_refresher->trigger();
}


void ScopeWidget::refreshFromConfig()
{
    auto *config = GrandSearchConfig::instance();
    for (SwitchWidget *switchWidget : m_switchWidgets) {
        if (!switchWidget)
            continue;
        const QString key = switchWidget->property(GRANDSEARCH_CONFIG_KEY_PROPERTY).toString();
        const bool enable = config->value(GRANDSEARCH_CONFIG_NAME, key).toBool();
        if (switchWidget->checked() != enable) {
            QSignalBlocker blocker(switchWidget);
            switchWidget->setChecked(enable);
        }
    }
}

void ScopeWidget::updateIcons()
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

bool ScopeWidget::isValid(const QString &item)
{
    if (item.isEmpty())
        return false;

    //默认路径
#ifdef QT_DEBUG
    char path[PATH_MAX] = {0};
    const char *defaultPath = realpath("../grand-search-daemon/", path);
#else
    auto defaultPath = PLUGIN_SEARCHER_DIR;
#endif
    static_assert(std::is_same<decltype(defaultPath), const char *>::value, "PLUGIN_SEARCHER_DIR is not a string.");

    QDir dir(defaultPath);

    auto entrys = dir.entryInfoList({"*.conf"}, QDir::Files, QDir::Name);
    for (const QFileInfo &entry : entrys) {
        QSettings conf(entry.absoluteFilePath(), QSettings::IniFormat);
        //插件名称
        QString name = conf.value("Grand Search/Name", "").toString();
        if (item == name)
            return true;
    }

    return false;
}
