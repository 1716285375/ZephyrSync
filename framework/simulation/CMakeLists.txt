add_library(zephyr_simulation STATIC)

target_include_directories(zephyr_simulation
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/../.."
)

target_sources(zephyr_simulation
    PRIVATE
        entity.h
        input_command.h
        world.h
)

target_link_libraries(zephyr_simulation
    PUBLIC
        zephyr_common
)

set_target_properties(zephyr_simulation PROPERTIES LINKER_LANGUAGE CXX)
zephyr_configure_target(zephyr_simulation)
