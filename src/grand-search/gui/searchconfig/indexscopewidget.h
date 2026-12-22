// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef INDEXSCOPEWIDGET_H
#define INDEXSCOPEWIDGET_H

#include "roundedbackground.h"

#include <QLabel>
#include <QVBoxLayout>

namespace GrandSearch {

class TipsLabel;

class IndexScopeWidget : public RoundedBackground
{
    Q_OBJECT
public:
    explicit IndexScopeWidget(QWidget *parent = nullptr);
    ~IndexScopeWidget() override;

private slots:
    void updateLinkStyle();

private:
    QVBoxLayout *m_mainLayout = nullptr;
    QLabel *m_groupLabel = nullptr;
    QLabel *m_linkLabel = nullptr;
    TipsLabel *m_contentLabel = nullptr;
};

}

#endif // INDEXSCOPEWIDGET_H
