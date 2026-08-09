add_library(zephyr_net STATIC)

target_include_directories(zephyr_net
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/../.."
)

target_sources(zephyr_net
    PRIVATE
        socket_error.h
        endpoint.h
        ack_tracker.h
        udp_socket.h
        network_impairment.h
)

target_link_libraries(zephyr_net
    PUBLIC
        zephyr_platform
        zephyr_common
)

set_target_properties(zephyr_net PROPERTIES LINKER_LANGUAGE CXX)
zephyr_configure_target(zephyr_net)
