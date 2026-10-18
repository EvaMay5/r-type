cmake_minimum_required(VERSION 3.20)

# Code shared by the client and the server: ids, replicated components, messages.
add_library(r-type-common STATIC
    common/src/Shared.cpp
)
target_include_directories(r-type-common PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/common/src)
target_link_libraries(r-type-common PUBLIC r-engine)

set(SERVER_SOURCES
    server/src/Main.cpp
    server/src/game/ServerGame.cpp
    server/src/game/Spawner.cpp
)

add_executable(r-type_server ${SERVER_SOURCES})

target_include_directories(r-type_server
    PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/server/src
    ${CMAKE_CURRENT_SOURCE_DIR}/server/src/components
    ${CMAKE_CURRENT_SOURCE_DIR}/server/src/systems
    ${CMAKE_CURRENT_SOURCE_DIR}/server/src/game
)

target_link_libraries(r-type_server PRIVATE r-type-common)

set(CLIENT_SOURCES
    client/src/Main.cpp
    client/src/game/Archetypes.cpp
)

add_executable(r-type_client ${CLIENT_SOURCES})

target_include_directories(r-type_client
    PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/client/src
    ${CMAKE_CURRENT_SOURCE_DIR}/client/src/components
    ${CMAKE_CURRENT_SOURCE_DIR}/client/src/systems
    ${CMAKE_CURRENT_SOURCE_DIR}/client/src/game
)

target_link_libraries(r-type_client PRIVATE r-type-common)
