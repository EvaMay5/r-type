cmake_minimum_required(VERSION 3.20)

# Header-only constants and ship movement shared by the server and the client.
add_library(r-type-common INTERFACE)
target_include_directories(r-type-common INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/common)
target_link_libraries(r-type-common INTERFACE r-engine-core r-protocol)

# ---- Server: headless, engine core + network module only (no SFML). ----

# Everything but main(), so the integration tests can run a real server.
add_library(r-type-server-core STATIC
    server/src/game/Game.cpp
    server/src/lobby/Lobby.cpp
    server/src/network/HandshakeGuard.cpp
    server/src/network/Server.cpp
    server/src/network/SessionTable.cpp
)

target_include_directories(r-type-server-core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/server/src
    ${CMAKE_CURRENT_SOURCE_DIR}/server/src/components
    ${CMAKE_CURRENT_SOURCE_DIR}/server/src/events
    ${CMAKE_CURRENT_SOURCE_DIR}/server/src/game
    ${CMAKE_CURRENT_SOURCE_DIR}/server/src/lobby
    ${CMAKE_CURRENT_SOURCE_DIR}/server/src/network
    ${CMAKE_CURRENT_SOURCE_DIR}/server/src/systems
)

target_link_libraries(r-type-server-core PUBLIC r-engine-core r-engine-network r-protocol r-type-common)

add_executable(r-type_server server/src/Main.cpp)
target_link_libraries(r-type_server PRIVATE r-type-server-core)

# Client networking without SFML: used by r-type_client and by the integration tests.
add_library(r-type-client-net STATIC client/src/network/ServerConnection.cpp)
target_include_directories(r-type-client-net PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/client/src/network)
target_link_libraries(r-type-client-net PUBLIC r-engine-network r-protocol)

# ---- Client: renderer, every engine module. ----

if(RTYPE_BUILD_CLIENT)
    add_executable(r-type_client
        client/src/Main.cpp
        client/src/Client.cpp
        client/src/world/EntityFactory.cpp
        client/src/world/ShipPrediction.cpp
        client/src/world/WorldMirror.cpp
    )

    target_include_directories(r-type_client PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/client/src
        ${CMAKE_CURRENT_SOURCE_DIR}/client/src/components
        ${CMAKE_CURRENT_SOURCE_DIR}/client/src/systems
        ${CMAKE_CURRENT_SOURCE_DIR}/client/src/world
    )

    target_link_libraries(r-type_client PRIVATE
        r-engine-graphics r-engine-input r-engine-audio r-type-client-net r-type-common)
endif()
