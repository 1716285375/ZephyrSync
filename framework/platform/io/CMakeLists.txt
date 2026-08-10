add_library(zephyr_platform_io STATIC)

target_include_directories(zephyr_platform_io
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/../../.."
)

target_sources(zephyr_platform_io
    PRIVATE
)

target_link_libraries(zephyr_platform_io
    PUBLIC
        zephyr_platform_socket
)

set_target_properties(zephyr_platform_io PROPERTIES LINKER_LANGUAGE CXX)
zephyr_configure_target(zephyr_platform_io)

add_subdirectory(windows)
