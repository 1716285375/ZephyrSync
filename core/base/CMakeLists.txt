add_library(zephyr_base STATIC)

target_include_directories(zephyr_base
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_sources(zephyr_base
    PRIVATE
        include/zephyr/base/sequence_number.hpp
        include/zephyr/base/result.hpp
        include/zephyr/base/time_types.hpp
)

set_target_properties(zephyr_base PROPERTIES LINKER_LANGUAGE CXX)
zephyr_configure_target(zephyr_base)
