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
# User-facing options (also set in CMakePresets.json)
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
# Core library targets
# ============================================================
add_subdirectory(core/base)

add_subdirectory(core/platform/linux)

add_subdirectory(core/transport)

add_subdirectory(core/protocol)

add_subdirectory(core/simulation)

add_subdirectory(core/replication)

add_subdirectory(core/aoi)

add_subdirectory(core/lag_compensation)

# Future milestones:
# add_subdirectory(core/metrics)

# ============================================================
# Application targets
# ============================================================
add_subdirectory(apps/zephyr_server)

add_subdirectory(apps/zephyr_test_client)

add_subdirectory(core/metrics)
add_subdirectory(apps/zephyr_bot)

# Future:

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
    # Prevent gtest from installing itself, and from overriding
    # our own C++ standard and warning flags.
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
    add_subdirectory(tests)
endif()
