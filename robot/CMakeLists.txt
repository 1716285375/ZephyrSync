add_executable(zephyr_robot
    main.cpp
)

target_link_libraries(zephyr_robot
    PRIVATE
        zephyr_metrics
        zephyr_replication
        zephyr_protocol
        zephyr_net
)

zephyr_configure_target(zephyr_robot)
