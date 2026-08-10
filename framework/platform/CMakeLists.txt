add_library(zephyr_platform STATIC)

target_include_directories(zephyr_platform
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/../.."
)

target_sources(zephyr_platform
    PRIVATE
        socket_error_win.cpp
        socket_runtime_win.cpp
)

target_link_libraries(zephyr_platform
    PUBLIC
        zephyr_common
)

set_target_properties(zephyr_platform PROPERTIES LINKER_LANGUAGE CXX)
zephyr_configure_target(zephyr_platform)
