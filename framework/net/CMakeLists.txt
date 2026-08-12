add_library(zephyr_net STATIC)

target_include_directories(zephyr_net
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/../.."
)

target_sources(zephyr_net
    PRIVATE
        ack_tracker.h
        ack_contracts.h
        sent_packet_tracker.h
        packet_metadata.h
        packet_transport.h
        udp_socket.h
        network_impairment.h
)

# Platform-specific UDP implementation
if(WIN32)
    target_sources(zephyr_net PRIVATE udp_socket_win.cpp)
    target_link_libraries(zephyr_net PUBLIC ws2_32)
else()
    target_sources(zephyr_net PRIVATE udp_socket_posix.cpp)
endif()

target_link_libraries(zephyr_net
    PUBLIC
        zephyr_platform_socket
        zephyr_session
        zephyr_protocol
        zephyr_common
)

set_target_properties(zephyr_net PROPERTIES LINKER_LANGUAGE CXX)
zephyr_configure_target(zephyr_net)
