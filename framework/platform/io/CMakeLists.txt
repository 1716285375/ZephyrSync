add_library(zephyr_platform_io STATIC)

target_include_directories(zephyr_platform_io
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/../../.."
)

target_sources(zephyr_platform_io
    PRIVATE
        io_operation.h
        packet_buffer.h
        io_context.h
        io_completion.h
        async_io_service.h
        buffer_pool.h
)

target_link_libraries(zephyr_platform_io
    PUBLIC
        zephyr_platform_socket
)

set_target_properties(zephyr_platform_io PROPERTIES LINKER_LANGUAGE CXX)
zephyr_configure_target(zephyr_platform_io)

add_subdirectory(windows)
