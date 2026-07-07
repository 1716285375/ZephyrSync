add_library(zephyr_protocol STATIC)

target_include_directories(zephyr_protocol
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_sources(zephyr_protocol
    PRIVATE
        include/zephyr/protocol/protocol_constants.hpp
        include/zephyr/protocol/messages.hpp
        include/zephyr/protocol/byte_writer.hpp
        include/zephyr/protocol/byte_reader.hpp
)

target_link_libraries(zephyr_protocol
    PUBLIC
        zephyr_base
)

set_target_properties(zephyr_protocol PROPERTIES LINKER_LANGUAGE CXX)
zephyr_configure_target(zephyr_protocol)
