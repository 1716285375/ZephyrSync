add_library(zephyr_transport STATIC)

target_include_directories(zephyr_transport
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_sources(zephyr_transport
    PRIVATE
        include/zephyr/transport/ack_tracker.hpp
        include/zephyr/transport/endpoint.hpp
        include/zephyr/transport/network_impairment.hpp
        include/zephyr/transport/socket_error.hpp
        include/zephyr/transport/udp_socket.hpp
)

target_link_libraries(zephyr_transport
    PUBLIC
        zephyr_platform
)

set_target_properties(zephyr_transport PROPERTIES LINKER_LANGUAGE CXX)
zephyr_configure_target(zephyr_transport)
