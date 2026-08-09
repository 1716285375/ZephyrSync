add_executable(zephyr_client
    main.cpp
)

target_link_libraries(zephyr_client
    PRIVATE
        zephyr_replication
        zephyr_protocol
        zephyr_net
)

zephyr_configure_target(zephyr_client)
