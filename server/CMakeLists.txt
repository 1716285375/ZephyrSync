add_executable(zephyr_server
    main.cpp
)

target_link_libraries(zephyr_server
    PRIVATE
        zephyr_lag_compensation
        zephyr_metrics
        zephyr_aoi
        zephyr_replication
        zephyr_simulation
        zephyr_protocol
        zephyr_net
)

zephyr_configure_target(zephyr_server)
