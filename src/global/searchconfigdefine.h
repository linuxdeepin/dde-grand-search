// SPDX-FileCopyrightText: 2021 - 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SEARCHCONFIGDEFINE_H
#define SEARCHCONFIGDEFINE_H

// 全局搜索后端的名称
#define GRANDSEARCH_DAEMON_NAME "dde-grand-search-daemon"
#define GRANDSEARCH_NAME "dde-grand-search"

// DConfig 配置标识
#define GRANDSEARCH_CONFIG_APP_ID "org.deepin.dde.grand-search"
#define GRANDSEARCH_CONFIG_NAME "org.deepin.dde.grand-search"

// 文管 DConfig 配置标识（全局搜索读取的搜索功能开关）
#define GRANDSEARCH_FILE_MANAGER_CONFIG_APP_ID "org.deepin.dde.file-manager"
#define GRANDSEARCH_FILE_MANAGER_SEARCH_CONFIG_NAME "org.deepin.dde.file-manager.search"

// 全局搜索 DConfig 键：默认搜索引擎（公开读写契约）
#define GRANDSEARCH_KEY_DEFAULT_SEARCH_ENGINE "defaultSearchEngine"
#define GRANDSEARCH_KEY_CUSTOM_SEARCH_ENGINE_URL "customSearchEngineUrl"

// 搜索范围开关
#define GRANDSEARCH_KEY_ENABLE_FILE_SEARCH "enableFileSearch"
#define GRANDSEARCH_KEY_ENABLE_FOLDER_SEARCH "enableFolderSearch"
#define GRANDSEARCH_KEY_ENABLE_DOCUMENT_SEARCH "enableDocumentSearch"
#define GRANDSEARCH_KEY_ENABLE_VIDEO_SEARCH "enableVideoSearch"
#define GRANDSEARCH_KEY_ENABLE_AUDIO_SEARCH "enableAudioSearch"
#define GRANDSEARCH_KEY_ENABLE_PICTURE_SEARCH "enablePictureSearch"
#define GRANDSEARCH_KEY_ENABLE_SETTING_SEARCH "enableSettingSearch"
#define GRANDSEARCH_KEY_ENABLE_APP_SEARCH "enableAppSearch"
#define GRANDSEARCH_KEY_ENABLE_APPSTORE_SEARCH "enableAppStoreSearch"
#define GRANDSEARCH_KEY_ENABLE_WEB_SEARCH "enableWebSearch"

// 智能搜索
#define GRANDSEARCH_KEY_ENABLE_SEMANTIC_SEARCH "enableSemanticSearch"

// 拖尾
#define GRANDSEARCH_KEY_TAILER_SHOW_PARENT_DIR "tailerShowParentDir"

// 最佳匹配
#define GRANDSEARCH_KEY_ENABLE_BEST_MATCH "enableBestMatch"
#define GRANDSEARCH_KEY_BEST_MATCH_FIRST_ITEM_LIMIT "bestMatchFirstItemLimit"
#define GRANDSEARCH_KEY_BEST_MATCH_FIRST_WAIT_TIME "bestMatchFirstWaitTime"
#define GRANDSEARCH_KEY_BEST_MATCH_MAX_COUNT "bestMatchMaxCount"

// 搜索体验计划
#define GRANDSEARCH_KEY_ENABLE_EXPERIENCE_PLAN "enableExperiencePlan"

// 授权提示
#define GRANDSEARCH_KEY_AUTH_PROMPT_DISMISSED "authPromptDismissed"

// 文管搜索 DConfig 键
#define GRANDSEARCH_FM_KEY_ENABLE_FILE_INDEX_SEARCH "enableFileIndexSearch"
#define GRANDSEARCH_FM_KEY_ENABLE_FULL_TEXT_SEARCH "enableFullTextSearch"
#define GRANDSEARCH_FM_KEY_ENABLE_OCR_TEXT_SEARCH "enableOcrTextSearch"

// 文管搜索设置页分组
#define GRANDSEARCH_FILE_MANAGER_SEARCH_SETTING_GROUP "10_advance.00_search"

// 搜索引擎合法取值
#define GRANDSEARCH_WEB_SEARCHENGINE_GOOGLE         "Google"
#define GRANDSEARCH_WEB_SEARCHENGINE_BING           "Bing"
#define GRANDSEARCH_WEB_SEARCHENGINE_BAIDU          "Baidu"
#define GRANDSEARCH_WEB_SEARCHENGINE_YAHOO          "Yahoo"
#define GRANDSEARCH_WEB_SEARCHENGINE_360            "360"
#define GRANDSEARCH_WEB_SEARCHENGINE_360AI          "360AI"
#define GRANDSEARCH_WEB_SEARCHENGINE_SOGOU          "Sogou"
#define GRANDSEARCH_WEB_SEARCHENGINE_CUSTOM         "Custom"

// 旧版本地 INI 配置键（仅用于一次性迁移）
#define GRANDSEARCH_LEGACY_SEARCH_GROUP            "Search_Group"
#define GRANDSEARCH_LEGACY_TAILER_GROUP            "Tailer_File_Group"
#define GRANDSEARCH_LEGACY_TAILER_PARENTDIR        "tailer.file.parentDir"
#define GRANDSEARCH_LEGACY_PLAN_GROUP              "Plan_Group"
#define GRANDSEARCH_LEGACY_PLAN_EXPERIENCE         "plan.experience"
#define GRANDSEARCH_LEGACY_AUTHPROMPT_GROUP        "AuthPrompt_Group"
#define GRANDSEARCH_LEGACY_AUTHPROMPT_DISMISSED    "authPrompt.dismissed"
#define GRANDSEARCH_LEGACY_CUSTOM_GROUP            "Custom_Group"
#define GRANDSEARCH_LEGACY_CUSTOM_BESTMATCH        "custom.bestMatch"
#define GRANDSEARCH_LEGACY_CUSTOM_BESTMATCH_FIRSTITEMLIMIT "custom.bestMatch.firstItemLimit"
#define GRANDSEARCH_LEGACY_CUSTOM_BESTMATCH_FIRSTWAITTIME  "custom.bestMatch.firstWaitTime"
#define GRANDSEARCH_LEGACY_CUSTOM_BESTMATCH_MAXCOUNT       "custom.bestMatch.maxCount"
#define GRANDSEARCH_LEGACY_WEB_GROUP               "Web_Group"
#define GRANDSEARCH_LEGACY_WEB_SEARCHENGINE        "web.searchEngine"
#define GRANDSEARCH_LEGACY_WEB_SEARCHENGINE_CUSTOM_ADDR "web.searchEngine.customAddr"
#define GRANDSEARCH_LEGACY_SEMANTIC_GROUP          "Semantic_Group"
#define GRANDSEARCH_LEGACY_SEMANTIC_ENABLED        "semantic.enabled"

// 控件存储配置键的动态属性名
#define GRANDSEARCH_CONFIG_KEY_PROPERTY "configKey"

// 配置切换界面参数
#define SWITCHWIDGETWIDTH       476
#define SWITCHWIDGETHEIGHT      36
#define SWITCHWIDGETICONSIZE    24
#define CHECKBOXITEMWIDTH       476
#define CHECKBOXITEMHEIGHT      36
#define COMBOBOXWIDGETWIDTH     476
#define COMBOBOXWIDGETHEIGHT    48
#define DETAILCHECKBOXITEMHEIGHT 57
#define DETAILSWITCHWIDGETHEIGHT 68

#endif // SEARCHCONFIGDEFINE_H
