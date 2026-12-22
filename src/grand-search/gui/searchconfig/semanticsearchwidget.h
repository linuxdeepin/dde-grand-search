// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SEMANTICSEARCHWIDGET_H
#define SEMANTICSEARCHWIDGET_H

#include "roundedbackground.h"

#include <DSwitchButton>

namespace GrandSearch {

class ConfigChangeDebouncer;

class TipsLabel;

class SemanticSearchWidget : public RoundedBackground
{
    Q_OBJECT
public:
    explicit SemanticSearchWidget(QWidget *parent = nullptr);
    ~SemanticSearchWidget() override;

private slots:
    void onSwitchToggled(bool checked);
    void onConfigChanged(const QString &config, const QString &key);

private:
    void initUi();
    void initConnect();
    void refreshFromConfig();

private:
    DTK_WIDGET_NAMESPACE::DSwitchButton *m_switchBtn = nullptr;
    ConfigChangeDebouncer *m_refresher = nullptr;
};

}

#endif // SEMANTICSEARCHWIDGET_H
