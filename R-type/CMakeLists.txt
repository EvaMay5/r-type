cmake_minimum_required(VERSION 3.20)

# Code shared by the client and the server (network protocol).
add_library(r-type_common STATIC
    common/src/Protocol.cpp
)

target_include_directories(r-type_common
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/common/src
)

target_link_libraries(r-type_common PUBLIC r-engine)

set(SERVER_SOURCES
    server/src/Main.cpp
    server/src/GameServer.cpp
)


add_executable(r-type_server ${SERVER_SOURCES})

target_include_directories(r-type_server
    PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/server/src
    ${CMAKE_CURRENT_SOURCE_DIR}/server/src/components
)

target_link_libraries(r-type_server PRIVATE r-type_common)

set(CLIENT_SOURCES
    client/src/Main.cpp
    client/src/GameClient.cpp
)

add_executable(r-type_client ${CLIENT_SOURCES})

target_include_directories(r-type_client
    PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/client/src
    ${CMAKE_CURRENT_SOURCE_DIR}/client/src/components
    ${CMAKE_CURRENT_SOURCE_DIR}/client/src/systems
)

target_link_libraries(r-type_client PRIVATE r-type_common)
