add_library(zephyr_lag_compensation STATIC)

target_include_directories(zephyr_lag_compensation
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/../.."
)

target_sources(zephyr_lag_compensation
    PRIVATE
        history_buffer.h
        tick_mapper.h
        hit_detection.h
)

target_link_libraries(zephyr_lag_compensation
    PUBLIC
        zephyr_simulation
        zephyr_aoi
)

set_target_properties(zephyr_lag_compensation PROPERTIES LINKER_LANGUAGE CXX)
zephyr_configure_target(zephyr_lag_compensation)
