add_library(zephyr_platform_io_windows STATIC)

target_include_directories(zephyr_platform_io_windows
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/../../../.."
)

target_sources(zephyr_platform_io_windows
    PRIVATE
)

target_link_libraries(zephyr_platform_io_windows
    PUBLIC
        zephyr_platform_io
)

set_target_properties(zephyr_platform_io_windows PROPERTIES LINKER_LANGUAGE CXX)
zephyr_configure_target(zephyr_platform_io_windows)
