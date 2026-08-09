add_library(zephyr_metrics STATIC)

target_include_directories(zephyr_metrics
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/../.."
)

target_sources(zephyr_metrics
    PRIVATE
        stats.h
        csv_writer.h
)

set_target_properties(zephyr_metrics PROPERTIES LINKER_LANGUAGE CXX)
zephyr_configure_target(zephyr_metrics)
