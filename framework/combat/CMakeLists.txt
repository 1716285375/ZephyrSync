add_library(zephyr_combat STATIC)

target_include_directories(zephyr_combat
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/../.."
)

target_sources(zephyr_combat
    PRIVATE
        history_buffer.h
        tick_mapper.h
        hit_detection.h
)

target_link_libraries(zephyr_combat
    PUBLIC
        zephyr_simulation
        zephyr_aoi
)

set_target_properties(zephyr_combat PROPERTIES LINKER_LANGUAGE CXX)
zephyr_configure_target(zephyr_combat)
