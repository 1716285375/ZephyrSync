cmake_minimum_required(VERSION 3.28)

# ============================================================
# Project declaration
# ============================================================
project(ZephyrSync
    VERSION 0.1.0
    DESCRIPTION "C++20 authoritative game-server state synchronization framework"
    LANGUAGES CXX
)

# ============================================================
# C++ standard
# ============================================================
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

# ============================================================
# User-facing options
# ============================================================
option(ZEPHYR_BUILD_TESTS       "Build unit tests (requires GTest)"              OFF)
option(ZEPHYR_BUILD_BENCHMARKS  "Build benchmarks (requires google-benchmark)"   OFF)
option(ZEPHYR_ENABLE_GNS        "Enable GameNetworkingSockets transport"         OFF)
option(ZEPHYR_ENABLE_ASAN       "Enable AddressSanitizer"                       OFF)
option(ZEPHYR_ENABLE_UBSAN      "Enable UndefinedBehaviorSanitizer"             OFF)

# ============================================================
# Helper module
# ============================================================
list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(ZephyrTarget)

# ============================================================
# Common (base types — no dependencies)
# ============================================================
add_subdirectory(common/base)

# ============================================================
# Protocol (depends on common only)
# ============================================================
add_subdirectory(protocol/binary)

# ============================================================
# Framework (ordered by dependency chain)
# ============================================================
add_subdirectory(framework/platform)
add_subdirectory(framework/net)
add_subdirectory(framework/session)
add_subdirectory(framework/game)
add_subdirectory(framework/simulation)
add_subdirectory(framework/replication)
add_subdirectory(framework/aoi)
add_subdirectory(framework/lag_compensation)
add_subdirectory(framework/metrics)

# ============================================================
# Application targets
# ============================================================
add_subdirectory(server)
add_subdirectory(client)
add_subdirectory(robot)
add_subdirectory(examples)

# ============================================================
# Tests
# ============================================================
if(ZEPHYR_BUILD_TESTS)
    enable_testing()
    include(FetchContent)
    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG        v1.17.0
    )
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
    add_subdirectory(test)
endif()
