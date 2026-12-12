
add_library(app_assembly STATIC
    #application.h
    application.cpp
)

target_include_directories(app_assembly PUBLIC
    "${PROJECT_SOURCE_DIR}/src"
)
target_compile_features(app_assembly PUBLIC cxx_std_20)
target_link_libraries(app_assembly PRIVATE
    app_adapter_json
    app_adapter_logging
    app_adapter_qt
    app_business
    app_cfg_management
    app_infra
    app_ui
    Qt6::Widgets
)
