add_library(zephyr_game STATIC)

target_include_directories(zephyr_game
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/../.."
)

target_sources(zephyr_game
    PRIVATE
)

target_link_libraries(zephyr_game
    PUBLIC
        zephyr_session
)

set_target_properties(zephyr_game PROPERTIES LINKER_LANGUAGE CXX)
zephyr_configure_target(zephyr_game)
