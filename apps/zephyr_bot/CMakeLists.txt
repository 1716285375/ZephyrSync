add_executable(zephyr_bot
    src/main.cpp
)

target_link_libraries(zephyr_bot
    PRIVATE
        zephyr_metrics
        zephyr_replication
        zephyr_protocol
        zephyr_transport
)

zephyr_configure_target(zephyr_bot)
