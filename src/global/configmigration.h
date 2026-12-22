// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CONFIGMIGRATION_H
#define CONFIGMIGRATION_H

namespace GrandSearch {

/**
 * @brief 将旧版本地 INI 配置一次性迁移到 DConfig。
 *
 * 仅在 DConfig 可用且尚未完成迁移时执行；旧 INI 只读不写。
 * @return true 表示迁移已完成或无需迁移；false 表示当前条件不满足，可后续重试。
 */
bool migrateLegacyConfig();

}

#endif // CONFIGMIGRATION_H
