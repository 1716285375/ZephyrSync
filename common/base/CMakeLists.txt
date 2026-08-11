add_library(zephyr_common STATIC)

target_include_directories(zephyr_common
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/../.."
)

target_sources(zephyr_common
    PRIVATE
        result.h
        sequence_number.h
        time_types.h
        session_id.h
        transport_error.h
)

set_target_properties(zephyr_common PROPERTIES LINKER_LANGUAGE CXX)
zephyr_configure_target(zephyr_common)
