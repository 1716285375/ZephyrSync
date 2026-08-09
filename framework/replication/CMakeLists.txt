add_library(zephyr_replication STATIC)

target_include_directories(zephyr_replication
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/../.."
)

target_sources(zephyr_replication
    PRIVATE
        quantization.h
        snapshot.h
        snapshot_codec.h
)

target_link_libraries(zephyr_replication
    PUBLIC
        zephyr_protocol
)

set_target_properties(zephyr_replication PROPERTIES LINKER_LANGUAGE CXX)
zephyr_configure_target(zephyr_replication)
