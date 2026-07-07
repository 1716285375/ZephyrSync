# ---- Base unit tests ----
add_executable(zephyr_tests_base
    unit/base/test_dummy.cpp
    unit/base/test_sequence_number.cpp
)

target_link_libraries(zephyr_tests_base
    PRIVATE
        GTest::gtest_main
        zephyr_base
)

zephyr_configure_target(zephyr_tests_base)

add_test(NAME Base COMMAND zephyr_tests_base)

# ---- Protocol unit tests ----
add_executable(zephyr_tests_protocol
    unit/protocol/test_byte_rw.cpp
)

target_link_libraries(zephyr_tests_protocol
    PRIVATE
        GTest::gtest_main
        zephyr_protocol
)

zephyr_configure_target(zephyr_tests_protocol)

add_test(NAME Protocol.ByteRW COMMAND zephyr_tests_protocol)

# ---- Transport unit tests ----
add_executable(zephyr_tests_transport
    unit/transport/test_ack_tracker.cpp
)

target_link_libraries(zephyr_tests_transport
    PRIVATE
        GTest::gtest_main
        zephyr_transport
)

zephyr_configure_target(zephyr_tests_transport)

add_test(NAME Transport.AckTracker COMMAND zephyr_tests_transport)

# ---- Simulation unit tests ----
add_executable(zephyr_tests_simulation
    unit/simulation/test_world.cpp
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
    unit/replication/test_snapshot_codec.cpp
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
    unit/aoi/test_grid.cpp
)

target_link_libraries(zephyr_tests_aoi
    PRIVATE
        GTest::gtest_main
        zephyr_aoi
)

zephyr_configure_target(zephyr_tests_aoi)

add_test(NAME AOI COMMAND zephyr_tests_aoi)

# ---- Lag Compensation unit tests ----
add_executable(zephyr_tests_lag
    unit/lag_compensation/test_lag.cpp
)

target_link_libraries(zephyr_tests_lag
    PRIVATE
        GTest::gtest_main
        zephyr_lag_compensation
)

zephyr_configure_target(zephyr_tests_lag)

add_test(NAME LagCompensation COMMAND zephyr_tests_lag)
