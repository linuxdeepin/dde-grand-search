// SPDX-FileCopyrightText: 2022 - 2026 UnionTech Software Technology Co., Ltd.
#include "configchangedebouncer.h"
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "searchenginewidget.h"
#include "global/grandsearchconfig.h"
#include "global/searchengineutils.h"
#include "global/searchconfigdefine.h"
#include "global/searchhelper.h"
#include "comboboxwidget/comboboxwidget.h"
#include "tipslabel.h"

#include <DWidget>
#include <DComboBox>
#include <DFontSizeManager>
#include <DStyleOption>
#include <DLineEdit>

#include <QFontMetrics>
#include <QSignalBlocker>
#include <QLoggingCategory>

Q_DECLARE_LOGGING_CATEGORY(logGrandSearch)

#define Margin  10

DWIDGET_USE_NAMESPACE
DCORE_USE_NAMESPACE
using namespace GrandSearch;

SearchEngineWidget::SearchEngineWidget(QWidget *parent)
    : DWidget(parent)
{
    qCDebug(logGrandSearch) << "Creating SearchEngineWidget";

    m_refresher = new ConfigChangeDebouncer(this, [this]() { refreshFromConfig(); });

    m_groupLabel = new QLabel(tr("Default search engine"), this);
    m_groupLabel->adjustSize();

    m_mainLayout = new QVBoxLayout(this);
    m_mainLayout->setSpacing(4);
    m_mainLayout->setContentsMargins(0, 0, 0, 0);
    m_mainLayout->addWidget(m_groupLabel);

    QString content = tr("Search for keywords by the default search engine.");
    m_contentLabel = new TipsLabel(content, this);
    m_contentLabel->setWordWrap(true);
    m_mainLayout->addWidget(m_contentLabel);

    m_comboboxWidget = new ComboboxWidget(this);
    m_comboboxWidget->setFixedSize(COMBOBOXWIDGETWIDTH, COMBOBOXWIDGETHEIGHT);
    m_comboboxWidget->setEnableBackground(true);

    auto comboBox = m_comboboxWidget->getComboBox();
    QString display = tr("Default search engine is");
    int maxLabelWidth = m_comboboxWidget->width() - Margin - Margin - comboBox->width();
    QFont nameFont = DFontSizeManager::instance()->get(DFontSizeManager::T6);
    QFontMetrics contentFontMetrics(nameFont);
    QString elidedContent = contentFontMetrics.elidedText(display, Qt::ElideRight, maxLabelWidth);
    m_comboboxWidget->setTitle(elidedContent);

    m_mainLayout->addSpacerItem(new QSpacerItem(10, 10));
    m_mainLayout->addWidget(m_comboboxWidget);
    m_comboboxWidget->setProperty(GRANDSEARCH_CONFIG_NAME, GRANDSEARCH_KEY_DEFAULT_SEARCH_ENGINE);

    const QString lockTip = tr("This setting is managed by the system administrator and cannot be changed.");
    m_engineLockTips = new TipsLabel(lockTip, this);
    m_engineLockTips->setWordWrap(true);
    m_engineLockTips->hide();
    m_mainLayout->addWidget(m_engineLockTips);

    m_lineEdit = new Dtk::Widget::DLineEdit(this);
    m_lineEdit->setPlaceholderText(tr("You need to use \"%0\" to replace the keyword in the URL"));
    m_lineEdit->hide();
    m_mainLayout->addWidget(m_lineEdit);

    m_urlLockTips = new TipsLabel(lockTip, this);
    m_urlLockTips->setWordWrap(true);
    m_urlLockTips->hide();
    m_mainLayout->addWidget(m_urlLockTips);

    connect(m_comboboxWidget, &ComboboxWidget::checkedChanged, this, &SearchEngineWidget::checkedChangedIndex);
    connect(m_lineEdit, &DLineEdit::textChanged, this, &SearchEngineWidget::setCustomSearchEngineAddress);
    connect(GrandSearchConfig::instance(), &GrandSearchConfig::valueChanged,
            this, &SearchEngineWidget::onConfigChanged);

    refreshFromConfig();

    qCDebug(logGrandSearch) << "SearchEngineWidget created successfully";
}

SearchEngineWidget::~SearchEngineWidget()
{
}

void SearchEngineWidget::onConfigChanged(const QString &config, const QString &key)
{
    if (m_updatingUi)
        return;
    if (config != QLatin1String(GRANDSEARCH_CONFIG_NAME))
        return;

    if (key == QLatin1String(GRANDSEARCH_KEY_DEFAULT_SEARCH_ENGINE)) {
        m_engineDirty = true;
    } else if (key == QLatin1String(GRANDSEARCH_KEY_CUSTOM_SEARCH_ENGINE_URL)) {
        m_urlDirty = true;
    } else {
        return;
    }

    if (m_refresher)
        m_refresher->trigger();
}


QString SearchEngineWidget::displayNameForEngine(const QString &engine) const
{
    if (engine == QLatin1String(GRANDSEARCH_WEB_SEARCHENGINE_BAIDU))
        return tr("Baidu");
    if (engine == QLatin1String(GRANDSEARCH_WEB_SEARCHENGINE_SOGOU))
        return tr("Sogou");
    if (engine == QLatin1String(GRANDSEARCH_WEB_SEARCHENGINE_360))
        return tr("360");
    if (engine == QLatin1String(GRANDSEARCH_WEB_SEARCHENGINE_360AI))
        return tr("360 AI Search");
    if (engine == QLatin1String(GRANDSEARCH_WEB_SEARCHENGINE_GOOGLE))
        return tr("Google");
    if (engine == QLatin1String(GRANDSEARCH_WEB_SEARCHENGINE_YAHOO))
        return tr("Yahoo");
    if (engine == QLatin1String(GRANDSEARCH_WEB_SEARCHENGINE_BING))
        return tr("Bing");
    if (engine == QLatin1String(GRANDSEARCH_WEB_SEARCHENGINE_CUSTOM))
        return tr("Custom");
    return engine;
}

void SearchEngineWidget::rebuildEngineList(const QString &selectedEngine)
{
    QStringList keys;
    if (SearchHelper::instance()->isSimplifiedChinese()) {
        keys << GRANDSEARCH_WEB_SEARCHENGINE_BAIDU
             << GRANDSEARCH_WEB_SEARCHENGINE_SOGOU
             << GRANDSEARCH_WEB_SEARCHENGINE_360
             << GRANDSEARCH_WEB_SEARCHENGINE_360AI
             << GRANDSEARCH_WEB_SEARCHENGINE_GOOGLE
             << GRANDSEARCH_WEB_SEARCHENGINE_YAHOO
             << GRANDSEARCH_WEB_SEARCHENGINE_BING
             << GRANDSEARCH_WEB_SEARCHENGINE_CUSTOM;
    } else {
        keys << GRANDSEARCH_WEB_SEARCHENGINE_GOOGLE
             << GRANDSEARCH_WEB_SEARCHENGINE_YAHOO
             << GRANDSEARCH_WEB_SEARCHENGINE_BING
             << GRANDSEARCH_WEB_SEARCHENGINE_BAIDU
             << GRANDSEARCH_WEB_SEARCHENGINE_CUSTOM;
    }

    // 合法预设引擎但不在当前语言列表中时，临时插入以确保正确显示
    if (SearchEngineUtils::isValidPresetEngine(selectedEngine) && !keys.contains(selectedEngine)) {
        int customIndex = keys.indexOf(GRANDSEARCH_WEB_SEARCHENGINE_CUSTOM);
        if (customIndex < 0)
            keys.append(selectedEngine);
        else
            keys.insert(customIndex, selectedEngine);
    }

    m_engineKeys = keys;

    auto comboBox = m_comboboxWidget->getComboBox();
    QSignalBlocker comboBlocker(comboBox);
    QSignalBlocker widgetBlocker(m_comboboxWidget);
    comboBox->clear();
    for (const QString &key : keys)
        comboBox->addItem(displayNameForEngine(key));
}

void SearchEngineWidget::refreshFromConfig()
{
    auto *config = GrandSearchConfig::instance();
    const QString configuredEngine = config->defaultSearchEngine();
    const QString customUrl = config->customSearchEngineUrl();
    const QString engine = (SearchEngineUtils::isValidPresetEngine(configuredEngine)
                            || configuredEngine == QLatin1String(GRANDSEARCH_WEB_SEARCHENGINE_CUSTOM))
            ? configuredEngine
            : SearchEngineUtils::defaultEngine();
    const bool engineDirty = m_engineDirty;
    const bool urlDirty = m_urlDirty;
    m_engineDirty = false;
    m_urlDirty = false;

    m_updatingUi = true;

    if (engineDirty) {
        rebuildEngineList(engine);
        auto comboBox = m_comboboxWidget->getComboBox();
        QSignalBlocker blocker(comboBox);
        QSignalBlocker widgetBlocker(m_comboboxWidget);
        const int index = m_engineKeys.indexOf(engine);
        if (comboBox->currentIndex() != index)
            comboBox->setCurrentIndex(index);
    }

    const bool custom = (engine == QLatin1String(GRANDSEARCH_WEB_SEARCHENGINE_CUSTOM));
    if (urlDirty || (engineDirty && custom)) {
        m_lineEdit->setAlert(false);
        if (m_lineEdit->text() != customUrl) {
            QSignalBlocker blocker(m_lineEdit);
            m_lineEdit->setText(customUrl);
        }
        if (custom && !customUrl.isEmpty() && !SearchEngineUtils::isValidCustomUrl(customUrl))
            m_lineEdit->setAlert(true);
    }
    updateCustomUrlVisibility(engine);

    applyLockState();
    m_updatingUi = false;
}

void SearchEngineWidget::updateCustomUrlVisibility(const QString &engine)
{
    const bool custom = (engine == QLatin1String(GRANDSEARCH_WEB_SEARCHENGINE_CUSTOM));
    m_lineEdit->setVisible(custom);
    if (!custom)
        m_lineEdit->setAlert(false);
}

void SearchEngineWidget::applyLockState()
{
    auto *config = GrandSearchConfig::instance();
    const bool engineLocked = config->isReadOnly(GRANDSEARCH_CONFIG_NAME,
                                                 GRANDSEARCH_KEY_DEFAULT_SEARCH_ENGINE);
    const bool urlLocked = config->isReadOnly(GRANDSEARCH_CONFIG_NAME,
                                              GRANDSEARCH_KEY_CUSTOM_SEARCH_ENGINE_URL);

    auto comboBox = m_comboboxWidget->getComboBox();
    comboBox->setEnabled(!engineLocked);
    m_lineEdit->setEnabled(!urlLocked);

    const bool urlVisible = !m_lineEdit->isHidden();
    m_engineLockTips->setVisible(engineLocked);
    m_urlLockTips->setVisible(urlLocked && urlVisible && !engineLocked);
}

void SearchEngineWidget::checkedChangedIndex(int index)
{
    if (m_updatingUi)
        return;

    ComboboxWidget *comboboxWidget = qobject_cast<ComboboxWidget *>(sender());
    if (!comboboxWidget) {
        comboboxWidget = m_comboboxWidget;
    }
    if (!comboboxWidget)
        return;

    if (index < 0 || index >= m_engineKeys.size())
        return;

    const QString engine = m_engineKeys.at(index);
    qCDebug(logGrandSearch) << "Search engine changed to:" << engine << "Index:" << index;

    auto *config = GrandSearchConfig::instance();
    m_updatingUi = true;
    const bool saved = config->setDefaultSearchEngine(engine);
    if (!saved) {
        qCWarning(logGrandSearch) << "Failed to save search engine:" << engine;
        m_updatingUi = false;
        m_engineDirty = true;
        m_urlDirty = true;
        refreshFromConfig();
        return;
    }

    if (engine == QLatin1String(GRANDSEARCH_WEB_SEARCHENGINE_CUSTOM)) {
        const QString customUrl = config->customSearchEngineUrl();
        if (m_lineEdit->text() != customUrl) {
            QSignalBlocker blocker(m_lineEdit);
            m_lineEdit->setText(customUrl);
        }
        m_lineEdit->setAlert(!customUrl.isEmpty() && !SearchEngineUtils::isValidCustomUrl(customUrl));
    }
    updateCustomUrlVisibility(engine);
    applyLockState();
    m_updatingUi = false;
}

void SearchEngineWidget::setCustomSearchEngineAddress(const QString &text)
{
    if (m_updatingUi)
        return;

    if (text.isEmpty()) {
        m_lineEdit->setAlert(false);
        return;
    }

    if (!SearchEngineUtils::isValidCustomUrl(text)) {
        m_lineEdit->setAlert(true);
        m_lineEdit->showAlertMessage(tr("Invalid URL"), m_lineEdit, 2000);
        return;
    }

    m_lineEdit->setAlert(false);
    m_updatingUi = true;
    const bool saved = GrandSearchConfig::instance()->setCustomSearchEngineUrl(text.trimmed());
    m_updatingUi = false;
    if (!saved)
        qCWarning(logGrandSearch) << "Failed to save custom search engine URL";
}
