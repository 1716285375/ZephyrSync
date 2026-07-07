add_library(zephyr_platform STATIC)

target_include_directories(zephyr_platform
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_sources(zephyr_platform
    PRIVATE
        include/zephyr/platform/socket_runtime.hpp
)

target_link_libraries(zephyr_platform
    PUBLIC
        zephyr_base
)

set_target_properties(zephyr_platform PROPERTIES LINKER_LANGUAGE CXX)
zephyr_configure_target(zephyr_platform)
