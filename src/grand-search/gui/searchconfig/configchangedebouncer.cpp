// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "configchangedebouncer.h"

#include <QTimer>

using namespace GrandSearch;

ConfigChangeDebouncer::ConfigChangeDebouncer(QObject *parent, std::function<void()> callback, int intervalMs)
    : QObject(parent)
    , m_timer(new QTimer(this))
    , m_callback(std::move(callback))
{
    m_timer->setSingleShot(true);
    m_timer->setInterval(intervalMs);
    connect(m_timer, &QTimer::timeout, this, [this]() {
        if (m_callback)
            m_callback();
    });
}

void ConfigChangeDebouncer::trigger()
{
    m_timer->start();
}
