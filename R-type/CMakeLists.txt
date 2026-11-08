cmake_minimum_required(VERSION 3.20)

# Protocol shared by the server and the client (encoded with the network module's Serializer).
add_library(r-type-common STATIC
    common/src/Protocol.cpp
)

target_include_directories(r-type-common PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/common/src)

target_link_libraries(r-type-common PUBLIC r-engine-core r-engine-network)

# ---- Server: headless, engine core + network module only (no SFML). ----

# Everything but main(), so the integration tests can run a real server.
add_library(r-type-server-core STATIC
    server/src/GameServer.cpp
    server/src/Lobby.cpp
    server/src/ServerSceneBindings.cpp
    server/src/ServerScriptBindings.cpp
    server/src/World.cpp
)

target_include_directories(r-type-server-core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/server/src
    ${CMAKE_CURRENT_SOURCE_DIR}/server/src/components
    ${CMAKE_CURRENT_SOURCE_DIR}/server/src/systems
    ${CMAKE_CURRENT_SOURCE_DIR}/server/src/behaviors
)

target_link_libraries(r-type-server-core PUBLIC r-type-common r-engine-scripting r-engine-scene)

add_executable(r-type_server server/src/Main.cpp)
target_link_libraries(r-type_server PRIVATE r-type-server-core)

# ---- Client: renderer, every engine module. ----

if(RTYPE_BUILD_CLIENT)
    add_executable(r-type_client
        client/src/Main.cpp
        client/src/GameClient.cpp
    )

    target_include_directories(r-type_client PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/client/src
        ${CMAKE_CURRENT_SOURCE_DIR}/client/src/components
        ${CMAKE_CURRENT_SOURCE_DIR}/client/src/systems
    )

    target_link_libraries(r-type_client PRIVATE
        r-engine-graphics r-engine-input r-engine-audio r-engine-scene-client r-type-common)

    add_custom_command(TARGET r-type_client POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/assets
            $<TARGET_FILE_DIR:r-type_client>/assets
    )
endif()
