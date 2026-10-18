cmake_minimum_required(VERSION 3.20)

find_package(SFML 3 COMPONENTS Graphics Window Audio System CONFIG REQUIRED)
find_package(asio CONFIG REQUIRED)
find_package(Threads REQUIRED)

add_library(r-engine STATIC
    src/Engine.cpp
    src/graphics/GraphicsManager.cpp
    src/input/InputManager.cpp
    src/resources/ResourceManager.cpp
    src/sound/SoundManager.cpp
    src/network/NetServer.cpp
    src/network/NetClient.cpp
    src/network/protocol/Protocol.cpp
    src/network/protocol/Header.cpp
    src/network/protocol/Connection.cpp
    src/network/transport/UdpSocket.cpp
    src/network/replication/ServerReplication.cpp
    src/network/replication/ClientReplication.cpp
)

set_target_properties(r-engine PROPERTIES CXX_STANDARD 20)

target_include_directories(r-engine PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/src/components
    ${CMAKE_CURRENT_SOURCE_DIR}/src/systems
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ecs
    ${CMAKE_CURRENT_SOURCE_DIR}/src/graphics
    ${CMAKE_CURRENT_SOURCE_DIR}/src/input
    ${CMAKE_CURRENT_SOURCE_DIR}/src/network
    ${CMAKE_CURRENT_SOURCE_DIR}/src/network/serial
    ${CMAKE_CURRENT_SOURCE_DIR}/src/network/transport
    ${CMAKE_CURRENT_SOURCE_DIR}/src/network/protocol
    ${CMAKE_CURRENT_SOURCE_DIR}/src/network/messages
    ${CMAKE_CURRENT_SOURCE_DIR}/src/network/replication
    ${CMAKE_CURRENT_SOURCE_DIR}/src/resources
    ${CMAKE_CURRENT_SOURCE_DIR}/src/sound
    ${CMAKE_CURRENT_SOURCE_DIR}/src/event_bus
)

# Standalone Asio (no Boost)
target_compile_definitions(r-engine PUBLIC ASIO_STANDALONE)
if(WIN32)
    # Windows 10 API, and the socket libraries Asio needs.
    target_compile_definitions(r-engine PUBLIC _WIN32_WINNT=0x0A00)
    target_link_libraries(r-engine PUBLIC ws2_32 mswsock)
endif()

target_link_libraries(r-engine PUBLIC
    SFML::Graphics
    SFML::Window
    SFML::Audio
    SFML::System
    asio::asio
    Threads::Threads
)
