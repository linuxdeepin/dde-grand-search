// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CONFIGCHANGEDEBOUNCER_H
#define CONFIGCHANGEDEBOUNCER_H

#include <QObject>

#include <functional>

class QTimer;

namespace GrandSearch {

/**
 * @brief 配置变化刷新防抖器
 *
 * 收到连续配置变化时重置单发定时器，静默 intervalMs 后仅执行一次回调。
 */
class ConfigChangeDebouncer : public QObject
{
    Q_OBJECT
public:
    explicit ConfigChangeDebouncer(QObject *parent, std::function<void()> callback, int intervalMs = 50);
    void trigger();

private:
    QTimer *m_timer = nullptr;
    std::function<void()> m_callback;
};

}

#endif // CONFIGCHANGEDEBOUNCER_H
