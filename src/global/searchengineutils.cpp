// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "searchengineutils.h"
#include "global/searchconfigdefine.h"
#include "global/searchhelper.h"

#include <QHash>

using namespace GrandSearch;

namespace {

const QStringList &presetEngineList()
{
    static const QStringList engines{
        GRANDSEARCH_WEB_SEARCHENGINE_BAIDU,
        GRANDSEARCH_WEB_SEARCHENGINE_SOGOU,
        GRANDSEARCH_WEB_SEARCHENGINE_360,
        GRANDSEARCH_WEB_SEARCHENGINE_360AI,
        GRANDSEARCH_WEB_SEARCHENGINE_GOOGLE,
        GRANDSEARCH_WEB_SEARCHENGINE_YAHOO,
        GRANDSEARCH_WEB_SEARCHENGINE_BING
    };
    return engines;
}

const QHash<QString, QString> &presetUrlTemplates()
{
    static const QHash<QString, QString> templates{
        { GRANDSEARCH_WEB_SEARCHENGINE_BAIDU, QStringLiteral("https://www.baidu.com/s?&wd=%0") },
        { GRANDSEARCH_WEB_SEARCHENGINE_SOGOU, QStringLiteral("https://www.sogou.com/web?query=%0") },
        { GRANDSEARCH_WEB_SEARCHENGINE_360, QStringLiteral("https://www.so.com/s?&q=%0") },
        { GRANDSEARCH_WEB_SEARCHENGINE_360AI, QStringLiteral("https://www.sou.com/?q=%0&src=ec_tongxin") },
        { GRANDSEARCH_WEB_SEARCHENGINE_GOOGLE, QStringLiteral("https://www.google.com/search?q=%0") },
        { GRANDSEARCH_WEB_SEARCHENGINE_YAHOO, QStringLiteral("https://search.yahoo.com/search?p=%0") },
        { GRANDSEARCH_WEB_SEARCHENGINE_BING, QStringLiteral("https://bing.com/search?q=%0") }
    };
    return templates;
}

}   // namespace

QStringList SearchEngineUtils::presetEngines()
{
    return presetEngineList();
}

bool SearchEngineUtils::isValidPresetEngine(const QString &engine)
{
    return presetEngineList().contains(engine);
}

bool SearchEngineUtils::isValidEngineValue(const QString &engine)
{
    return engine.isEmpty()
            || engine == QLatin1String(GRANDSEARCH_WEB_SEARCHENGINE_CUSTOM)
            || isValidPresetEngine(engine);
}

bool SearchEngineUtils::isValidCustomUrl(const QString &url)
{
    const QString value = url.trimmed();
    if (value.isEmpty())
        return false;

    for (const QChar ch : value) {
        if (ch.isSpace() || ch.category() == QChar::Other_Control)
            return false;
    }

    const QString lower = value.toLower();
    const bool httpScheme = lower.startsWith(QLatin1String("http://"));
    const bool httpsScheme = lower.startsWith(QLatin1String("https://"));
    if (!httpScheme && !httpsScheme)
        return false;

    if (!value.contains(QLatin1String("%0")))
        return false;

    return true;
}

QString SearchEngineUtils::defaultEngine()
{
    return SearchHelper::instance()->isSimplifiedChinese()
            ? QString(GRANDSEARCH_WEB_SEARCHENGINE_BAIDU)
            : QString(GRANDSEARCH_WEB_SEARCHENGINE_GOOGLE);
}

SearchEngineUtils::ResolvedSearchEngineUrl SearchEngineUtils::resolveUrlTemplate(const QString &engine, const QString &customUrl)
{
    if (engine == QLatin1String(GRANDSEARCH_WEB_SEARCHENGINE_CUSTOM)) {
        if (isValidCustomUrl(customUrl))
            return { customUrl.trimmed(), false };
        return { presetUrlTemplates().value(defaultEngine()), true };
    }

    if (isValidPresetEngine(engine))
        return { presetUrlTemplates().value(engine), false };

    return { presetUrlTemplates().value(defaultEngine()), true };
}
