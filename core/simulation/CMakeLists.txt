add_library(zephyr_simulation STATIC)

target_include_directories(zephyr_simulation
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_sources(zephyr_simulation
    PRIVATE
        include/zephyr/simulation/entity.hpp
        include/zephyr/simulation/input_command.hpp
        include/zephyr/simulation/world.hpp
)

target_link_libraries(zephyr_simulation
    PUBLIC
        zephyr_base
)

set_target_properties(zephyr_simulation PROPERTIES LINKER_LANGUAGE CXX)
zephyr_configure_target(zephyr_simulation)
