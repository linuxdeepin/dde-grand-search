// SPDX-FileCopyrightText: 2022 - 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef INDEXWIDGET_H
#define INDEXWIDGET_H

#include <DWidget>

#include <QVBoxLayout>
#include <QLabel>

namespace GrandSearch {

class IndexScopeWidget;
class SemanticSearchWidget;

class IndexWidget : public Dtk::Widget::DWidget
{
    Q_OBJECT
public:
    explicit IndexWidget(QWidget *parent = nullptr);
    ~IndexWidget();

private:
    QVBoxLayout *m_mainLayout = nullptr;
    QLabel *m_groupLabel = nullptr;
    SemanticSearchWidget *m_semanticSearchWidget = nullptr;
    IndexScopeWidget *m_indexScopeWidget = nullptr;
};

}
#endif // INDEXWIDGET_H
