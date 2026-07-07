add_executable(zephyr_test_client
    src/main.cpp
)

target_link_libraries(zephyr_test_client
    PRIVATE
        zephyr_replication
        zephyr_protocol
        zephyr_transport
)

zephyr_configure_target(zephyr_test_client)
