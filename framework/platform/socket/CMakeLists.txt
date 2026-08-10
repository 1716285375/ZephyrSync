add_library(zephyr_platform_socket STATIC)

target_include_directories(zephyr_platform_socket
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/../../.."
)

target_sources(zephyr_platform_socket
    PRIVATE
        socket_error.h
        socket_error_win.cpp
        socket_runtime.h
        socket_runtime_win.cpp
        native_socket.h
        socket_handle.h
        endpoint.h
)

target_link_libraries(zephyr_platform_socket
    PUBLIC
        zephyr_common
        ws2_32
)

set_target_properties(zephyr_platform_socket PROPERTIES LINKER_LANGUAGE CXX)
zephyr_configure_target(zephyr_platform_socket)
