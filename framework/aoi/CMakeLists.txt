add_library(zephyr_aoi STATIC)

target_include_directories(zephyr_aoi
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/../.."
)

target_sources(zephyr_aoi
    PRIVATE
        grid_types.h
        uniform_grid.h
        interest_manager.h
        bandwidth_budget.h
)

target_link_libraries(zephyr_aoi
    PUBLIC
        zephyr_common
)

set_target_properties(zephyr_aoi PROPERTIES LINKER_LANGUAGE CXX)
zephyr_configure_target(zephyr_aoi)
