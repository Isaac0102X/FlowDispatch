add_library(app_adapter_logging STATIC
    sink_factory.cpp
    ../spdlog/spdlog_logger.cpp
)

target_link_libraries(app_adapter_logging
    PUBLIC app_infra
    PRIVATE spdlog::spdlog_header_only
)
