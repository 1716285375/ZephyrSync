add_executable(zephyr_server
    src/main.cpp
)

target_link_libraries(zephyr_server
    PRIVATE
        zephyr_lag_compensation
        zephyr_aoi
        zephyr_replication
        zephyr_simulation
        zephyr_protocol
        zephyr_transport
)

zephyr_configure_target(zephyr_server)
