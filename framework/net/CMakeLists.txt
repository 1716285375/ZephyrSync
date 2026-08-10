add_library(zephyr_net STATIC)

target_include_directories(zephyr_net
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/../.."
)

target_sources(zephyr_net
    PRIVATE
        endpoint.h
        ack_tracker.h
        udp_socket.h
        udp_socket_win.cpp
        network_impairment.h
)

target_link_libraries(zephyr_net
    PUBLIC
        zephyr_platform_socket
        zephyr_common
        ws2_32
)

set_target_properties(zephyr_net PROPERTIES LINKER_LANGUAGE CXX)
zephyr_configure_target(zephyr_net)
