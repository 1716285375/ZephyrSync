add_library(zephyr_session STATIC)

target_include_directories(zephyr_session
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/../.."
)

target_sources(zephyr_session
    PRIVATE
)

target_link_libraries(zephyr_session
    PUBLIC
        zephyr_net
)

set_target_properties(zephyr_session PROPERTIES LINKER_LANGUAGE CXX)
zephyr_configure_target(zephyr_session)
