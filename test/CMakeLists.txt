# ---- Common unit tests ----
add_executable(zephyr_tests_common
    common/test_dummy.cpp
    common/test_sequence_number.cpp
)

target_link_libraries(zephyr_tests_common
    PRIVATE
        GTest::gtest_main
        zephyr_common
)

zephyr_configure_target(zephyr_tests_common)

add_test(NAME Common COMMAND zephyr_tests_common)

# ---- Protocol unit tests ----
add_executable(zephyr_tests_protocol
    protocol/test_byte_rw.cpp
    protocol/test_packet_codec.cpp
)

target_link_libraries(zephyr_tests_protocol
    PRIVATE
        GTest::gtest_main
        zephyr_protocol
)

zephyr_configure_target(zephyr_tests_protocol)

add_test(NAME Protocol.ByteRW COMMAND zephyr_tests_protocol)

# ---- Net unit tests ----
add_executable(zephyr_tests_net
    framework/test_ack_tracker.cpp
    framework/test_ack_tracker_advanced.cpp
    common/test_transport_contracts.cpp
    framework/test_packet_transport.cpp
)

target_link_libraries(zephyr_tests_net
    PRIVATE
        GTest::gtest_main
        zephyr_net
)

zephyr_configure_target(zephyr_tests_net)

add_test(NAME Net.AckTracker COMMAND zephyr_tests_net)

# ---- Simulation unit tests ----
add_executable(zephyr_tests_simulation
    framework/test_world.cpp
)

target_link_libraries(zephyr_tests_simulation
    PRIVATE
        GTest::gtest_main
        zephyr_simulation
)

zephyr_configure_target(zephyr_tests_simulation)

add_test(NAME Simulation.World COMMAND zephyr_tests_simulation)

# ---- Replication unit tests ----
add_executable(zephyr_tests_replication
    framework/test_snapshot_codec.cpp
)

target_link_libraries(zephyr_tests_replication
    PRIVATE
        GTest::gtest_main
        zephyr_replication
)

zephyr_configure_target(zephyr_tests_replication)

add_test(NAME Replication.SnapshotCodec COMMAND zephyr_tests_replication)

# ---- AOI unit tests ----
add_executable(zephyr_tests_aoi
    framework/test_grid.cpp
)

target_link_libraries(zephyr_tests_aoi
    PRIVATE
        GTest::gtest_main
        zephyr_aoi
)

zephyr_configure_target(zephyr_tests_aoi)

add_test(NAME AOI COMMAND zephyr_tests_aoi)

# ---- Lag Compensation unit tests ----
add_executable(zephyr_tests_lag_compensation
    framework/test_combat.cpp
)

target_link_libraries(zephyr_tests_lag_compensation
    PRIVATE
        GTest::gtest_main
        zephyr_lag_compensation
)

zephyr_configure_target(zephyr_tests_lag_compensation)

add_test(NAME LagCompensation COMMAND zephyr_tests_lag_compensation)

# ---- Platform / Net integration tests ----
add_executable(zephyr_tests_platform
    framework/test_udp_socket.cpp
)

target_link_libraries(zephyr_tests_platform
    PRIVATE
        GTest::gtest_main
        zephyr_net
)

zephyr_configure_target(zephyr_tests_platform)

add_test(NAME Platform.UdpSocket COMMAND zephyr_tests_platform)

# ---- Platform I/O type tests ----
add_executable(zephyr_tests_io_types
    framework/test_io_types.cpp
    framework/test_buffer_pool.cpp
)

target_link_libraries(zephyr_tests_io_types
    PRIVATE
        GTest::gtest_main
        zephyr_platform_io
)

zephyr_configure_target(zephyr_tests_io_types)

add_test(NAME Platform.IoTypes COMMAND zephyr_tests_io_types)

# ---- Platform I/O Windows tests ----
add_executable(zephyr_tests_iocp
    framework/test_iocp_basic.cpp
    framework/test_iocp_recv.cpp
    framework/test_iocp_send.cpp
    framework/test_iocp_pool.cpp
    framework/test_worker_pool.cpp
)

target_link_libraries(zephyr_tests_iocp
    PRIVATE
        GTest::gtest_main
        zephyr_platform_io_windows
)

zephyr_configure_target(zephyr_tests_iocp)

add_test(NAME Platform.IocpBasic COMMAND zephyr_tests_iocp)

# ---- Session unit tests ----
add_executable(zephyr_tests_session
    framework/test_network_shard.cpp
    framework/test_session_manager.cpp
)

target_link_libraries(zephyr_tests_session
    PRIVATE
        GTest::gtest_main
        zephyr_session
)

zephyr_configure_target(zephyr_tests_session)

add_test(NAME Session.NetworkShard COMMAND zephyr_tests_session)
