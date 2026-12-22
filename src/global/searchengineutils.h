// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SEARCHENGINEUTILS_H
#define SEARCHENGINEUTILS_H

#include <QString>
#include <QStringList>

namespace GrandSearch {
namespace SearchEngineUtils {

// 全部合法预设引擎（不含空串与 Custom）
QStringList presetEngines();

// 合法的完整枚举值：空串、预设引擎或 Custom
bool isValidEngineValue(const QString &engine);
bool isValidPresetEngine(const QString &engine);

// 自定义地址校验：非空、以 http:// 或 https:// 开头（大小写不敏感）、包含 %0
bool isValidCustomUrl(const QString &url);

// 当前系统语言默认引擎（简中 Baidu，其余 Google）
QString defaultEngine();

struct ResolvedSearchEngineUrl
{
    QString urlTemplate;
    bool fallback = false;
};

// 根据配置解析最终 URL 模板；空串/未知枚举/非法自定义地址回退语言默认引擎。
ResolvedSearchEngineUrl resolveUrlTemplate(const QString &engine, const QString &customUrl);

}
}

#endif // SEARCHENGINEUTILS_H
