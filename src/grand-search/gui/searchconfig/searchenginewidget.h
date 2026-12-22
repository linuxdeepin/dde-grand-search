// SPDX-FileCopyrightText: 2022 - 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SEARCHENGINEWIDGET_H
#define SEARCHENGINEWIDGET_H

#include <DWidget>
#include <DLabel>
#include <DLineEdit>

#include <QStringList>
#include <QVBoxLayout>

namespace GrandSearch {

class ConfigChangeDebouncer;

class ComboboxWidget;
class TipsLabel;

class SearchEngineWidget : public Dtk::Widget::DWidget
{
    Q_OBJECT
public:
    explicit SearchEngineWidget(QWidget *parent = nullptr);
    ~SearchEngineWidget();

private slots:
    void checkedChangedIndex(int index);
    void setCustomSearchEngineAddress(const QString &text);
    void onConfigChanged(const QString &config, const QString &key);

private:
    void refreshFromConfig();
    void rebuildEngineList(const QString &selectedEngine);
    void applyLockState();
    void updateCustomUrlVisibility(const QString &engine);
    QString displayNameForEngine(const QString &engine) const;

private:
    QVBoxLayout *m_mainLayout = nullptr;
    QLabel *m_groupLabel = nullptr;
    QLabel *m_contentLabel = nullptr;
    Dtk::Widget::DLineEdit *m_lineEdit = nullptr;

    ComboboxWidget *m_comboboxWidget = nullptr;
    TipsLabel *m_engineLockTips = nullptr;
    TipsLabel *m_urlLockTips = nullptr;
    ConfigChangeDebouncer *m_refresher = nullptr;

    QStringList m_engineKeys;   // 与下拉框项一一对应
    bool m_updatingUi = false;
    bool m_engineDirty = true;
    bool m_urlDirty = true;
};

}

#endif // SEARCHENGINEWIDGET_H
