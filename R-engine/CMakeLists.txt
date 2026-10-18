cmake_minimum_required(VERSION 3.20)

find_package(SFML 3 COMPONENTS Graphics Window Audio System CONFIG REQUIRED)
find_package(asio CONFIG REQUIRED)

add_library(r-engine STATIC
    src/Engine.cpp
    src/graphics/GraphicsManager.cpp
    src/input/InputManager.cpp
    src/resources/ResourceManager.cpp
    src/network/NetworkManager.cpp
    src/sound/SoundManager.cpp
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
    ${CMAKE_CURRENT_SOURCE_DIR}/src/resources
    ${CMAKE_CURRENT_SOURCE_DIR}/src/sound
    ${CMAKE_CURRENT_SOURCE_DIR}/src/event_bus
)

# Standalone Asio (no Boost)
target_compile_definitions(r-engine PUBLIC ASIO_STANDALONE)

target_link_libraries(r-engine PUBLIC
    SFML::Graphics
    SFML::Window
    SFML::Audio
    SFML::System
    asio::asio
)
