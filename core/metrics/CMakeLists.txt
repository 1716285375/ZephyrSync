add_library(zephyr_metrics STATIC)

target_include_directories(zephyr_metrics
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_sources(zephyr_metrics
    PRIVATE
        include/zephyr/metrics/csv_writer.hpp
        include/zephyr/metrics/stats.hpp
)

target_link_libraries(zephyr_metrics
    PUBLIC
        zephyr_base
)

set_target_properties(zephyr_metrics PROPERTIES LINKER_LANGUAGE CXX)
zephyr_configure_target(zephyr_metrics)
