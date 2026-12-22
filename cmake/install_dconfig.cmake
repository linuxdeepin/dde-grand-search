# SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
#
# SPDX-License-Identifier: GPL-3.0-or-later

# Install DConfig meta files, following the same convention as dde-file-manager.
function(INSTALL_DCONFIG CONFIG_NAME APP_ID)
    set(DConfigPath ${CMAKE_SOURCE_DIR}/assets/configs)
    if (QT_VERSION_MAJOR EQUAL 6)
        find_package(Dtk6 REQUIRED COMPONENTS Core)
    else()
        find_package(Dtk REQUIRED COMPONENTS Core)
    endif()

    if (DEFINED DSG_DATA_DIR)
        message(STATUS "DConfig install - AppId: ${APP_ID}, File: ${DConfigPath}/${CONFIG_NAME}")
        if (COMMAND dtk_add_config_meta_files)
            dtk_add_config_meta_files(APPID ${APP_ID}
                BASE ${DConfigPath}
                FILES ${DConfigPath}/${CONFIG_NAME})
        else()
            set(DSG_DATA_DIR ${CMAKE_INSTALL_PREFIX}/share/dsg)
            install(FILES ${DConfigPath}/${CONFIG_NAME}
                DESTINATION ${DSG_DATA_DIR}/configs/${APP_ID})
        endif()
    else()
        set(DSG_DATA_DIR ${CMAKE_INSTALL_PREFIX}/share/dsg)
        install(FILES ${DConfigPath}/${CONFIG_NAME}
            DESTINATION ${DSG_DATA_DIR}/configs/${APP_ID})
    endif()
endfunction()
