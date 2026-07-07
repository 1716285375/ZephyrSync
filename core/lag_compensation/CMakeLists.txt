add_library(zephyr_lag_compensation STATIC)

target_include_directories(zephyr_lag_compensation
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_sources(zephyr_lag_compensation
    PRIVATE
        include/zephyr/lag_compensation/history_buffer.hpp
        include/zephyr/lag_compensation/hit_detection.hpp
        include/zephyr/lag_compensation/tick_mapper.hpp
)

target_link_libraries(zephyr_lag_compensation
    PUBLIC
        zephyr_base
)

set_target_properties(zephyr_lag_compensation PROPERTIES LINKER_LANGUAGE CXX)
zephyr_configure_target(zephyr_lag_compensation)
