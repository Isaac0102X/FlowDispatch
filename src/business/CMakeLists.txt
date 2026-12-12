add_library(app_business STATIC
    # node_management/application/errors.h
    # node_management/application/node_controller.h
    # node_management/domain/node.h
    # node_management/domain/subscription.h
    # node_management/infrastructure/subscription_update_ports.h
    # node_management/infrastructure/my_uuid.h
    # node_management/infrastructure/protocol_config.h
    # node_management/infrastructure/subscription_repository.h
    # node_management/infrastructure/subscription_section.h
    node_management/application/node_controller.cpp
    node_management/domain/node.cpp
    node_management/domain/subscription.cpp
    node_management/infrastructure/subscription_repository.cpp
    node_management/infrastructure/subscription_section.cpp
)

target_link_libraries(app_business PUBLIC app_infra)

target_include_directories(app_business PUBLIC ${CMAKE_SOURCE_DIR}/src)
