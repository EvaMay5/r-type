cmake_minimum_required(VERSION 3.20)

# RTNP v1: shared by client and server so the two sides cannot drift apart.
# Standard library only (no SFML, no Asio).
add_library(r-protocol STATIC
    src/Codec.cpp
    src/Connection.cpp
    src/Header.cpp
    src/Messages.cpp
    src/OpcodeTable.cpp
    src/Packet.cpp
    src/SipHash.cpp
)

set_target_properties(r-protocol PROPERTIES CXX_STANDARD 20)

target_include_directories(r-protocol PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
