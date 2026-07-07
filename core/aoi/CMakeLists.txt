add_library(zephyr_aoi STATIC)

target_include_directories(zephyr_aoi
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_sources(zephyr_aoi
    PRIVATE
        include/zephyr/aoi/grid_types.hpp
        include/zephyr/aoi/uniform_grid.hpp
        include/zephyr/aoi/interest_manager.hpp
        include/zephyr/aoi/bandwidth_budget.hpp
)

target_link_libraries(zephyr_aoi
    PUBLIC
        zephyr_base
)

set_target_properties(zephyr_aoi PROPERTIES LINKER_LANGUAGE CXX)
zephyr_configure_target(zephyr_aoi)
