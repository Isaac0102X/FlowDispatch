set(PROJECT_SOURCES
        # ---- 主窗口 ----
        theme_manager.cpp
        icon.cpp
        main_window.cpp
        main_window.h
        main_window.ui

        config_edit_dialog.h
        config_edit_dialog.cpp
        subscription_list_dialog.h
        subscription_list_dialog.cpp

        # ---- 其它设置对话框 ----
        dialog_basic_settings.cpp
        dialog_basic_settings.h
        dialog_basic_settings.ui

        # ---- 资源文件 ----
        res/neko.qrc
        res/theme/feiyangqingyun/qss.qrc
        # TODO: 图标/qss 资源建议改名或替换成你自己的品牌资源
)

add_library(app_ui STATIC ${PROJECT_SOURCES})

target_include_directories(app_ui PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

#CMake 中用于启用 Qt 自动化工具 的配置命令
set_property(TARGET app_ui PROPERTY AUTOUIC ON)
set_property(TARGET app_ui PROPERTY AUTOMOC ON)
set_property(TARGET app_ui PROPERTY AUTORCC ON)

target_link_libraries(app_ui PUBLIC
    app_adapter_qt
    app_business
    app_cfg_management
    app_infra
    Qt6::Widgets
    Qt6::Network
    Qt6::Svg
)

target_include_directories(app_business PUBLIC ${CMAKE_SOURCE_DIR}/src)
