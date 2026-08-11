add_library(zephyr_protocol STATIC)

target_include_directories(zephyr_protocol
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/../.."
)

target_sources(zephyr_protocol
    PRIVATE
        protocol_constants.h
        messages.h
        byte_reader.h
        byte_writer.h
        packet_encoder.h
        packet_decoder.h
)

target_link_libraries(zephyr_protocol
    PUBLIC
        zephyr_common
        zephyr_net
)

set_target_properties(zephyr_protocol PROPERTIES LINKER_LANGUAGE CXX)
zephyr_configure_target(zephyr_protocol)
