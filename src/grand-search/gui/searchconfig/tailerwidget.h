// SPDX-FileCopyrightText: 2022 - 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef TAILWIDGET_H
#define TAILERWIDGET_H

#include "checkboxwidget/checkboxwidget.h"

#include <DWidget>
#include <DLabel>
#include <DCheckBox>

#include <QVBoxLayout>

namespace GrandSearch {

class ConfigChangeDebouncer;

class TailerWidget : public Dtk::Widget::DWidget
{
    Q_OBJECT
public:
    enum TailerProperty
    {
        ParentDirectory
    };

    explicit TailerWidget(QWidget *parent = nullptr);
    ~TailerWidget();

private slots:
    void onCheckBoxStateChanged(int index, bool checked);
    void onConfigChanged(const QString &config, const QString &key);

private:
    void refreshFromConfig();

private:
    QVBoxLayout *m_mainLayout = nullptr;
    QLabel *m_groupLabel = nullptr;
    QLabel *m_contentLabel = nullptr;
    CheckBoxWidget *m_checkBoxWidget = nullptr;
    ConfigChangeDebouncer *m_refresher = nullptr;
};

}

#endif   // TAILERWIDGET_H
