add_library(app_cfg_management STATIC
    config_registry.cpp
    basic_settings/log_config_section.cpp
    basic_settings/common_section.cpp
)

#TODO: 把里面的cfg_management的namespace改名成settings一下，记得连文件夹路径都要改

target_link_libraries(app_cfg_management PUBLIC app_infra)
