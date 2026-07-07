add_library(zephyr_replication STATIC)

target_include_directories(zephyr_replication
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_sources(zephyr_replication
    PRIVATE
        include/zephyr/replication/quantization.hpp
        include/zephyr/replication/snapshot.hpp
        include/zephyr/replication/snapshot_codec.hpp
)

target_link_libraries(zephyr_replication
    PUBLIC
        zephyr_protocol
)

set_target_properties(zephyr_replication PROPERTIES LINKER_LANGUAGE CXX)
zephyr_configure_target(zephyr_replication)
