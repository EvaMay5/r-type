cmake_minimum_required(VERSION 3.20)

# R-Engine is one core plus optional modules, each in its own static library.
# A program links the core and only the modules it adds to its Engine:
#
#   r-engine-core       Engine, IModule, ECS, events, math, gameplay systems. No dependency.
#   r-engine-network    NetworkManager (UDP)                       Asio
#   r-engine-resources  ResourceManager (textures, sounds, fonts)  SFML
#   r-engine-graphics   GraphicsManager (window, sprites)          SFML, resources
#   r-engine-input      InputManager (keyboard, window events)     SFML, graphics
#   r-engine-audio      SoundManager (sound effects, music)        SFML, resources

# Adds r-engine-<name> from modules/<name>/src, with its subfolders as include dirs.
function(rengine_add_module name)
    cmake_parse_arguments(MOD "" "" "SOURCES;DEPENDS" ${ARGN})
    set(root ${CMAKE_CURRENT_SOURCE_DIR}/modules/${name}/src)
    list(TRANSFORM MOD_SOURCES PREPEND ${root}/)
    add_library(r-engine-${name} STATIC ${MOD_SOURCES})
    set_target_properties(r-engine-${name} PROPERTIES CXX_STANDARD 20)
    target_include_directories(r-engine-${name} PUBLIC
        ${root} ${root}/components ${root}/systems ${root}/events)
    target_link_libraries(r-engine-${name} PUBLIC r-engine-core ${MOD_DEPENDS})
endfunction()

# ---- Core ----

add_library(r-engine-core STATIC
    core/src/Engine.cpp
)

set_target_properties(r-engine-core PROPERTIES CXX_STANDARD 20)

target_include_directories(r-engine-core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/core/src
    ${CMAKE_CURRENT_SOURCE_DIR}/core/src/components
    ${CMAKE_CURRENT_SOURCE_DIR}/core/src/systems
    ${CMAKE_CURRENT_SOURCE_DIR}/core/src/ecs
    ${CMAKE_CURRENT_SOURCE_DIR}/core/src/math
    ${CMAKE_CURRENT_SOURCE_DIR}/core/src/event_bus
)

# ---- Network module ----

find_package(asio CONFIG REQUIRED)

rengine_add_module(network SOURCES NetworkManager.cpp DEPENDS asio::asio)
# Standalone Asio (no Boost)
target_compile_definitions(r-engine-network PUBLIC ASIO_STANDALONE)
if(WIN32)
    target_compile_definitions(r-engine-network PUBLIC
    _WIN32_WINNT=0x0A00
)
endif()

# ---- SFML modules (not needed by a headless server) ----

if(RTYPE_BUILD_CLIENT)
    find_package(SFML 3 COMPONENTS Graphics Window Audio System CONFIG REQUIRED)

    rengine_add_module(resources SOURCES ResourceManager.cpp DEPENDS SFML::Graphics SFML::Audio)
    rengine_add_module(graphics SOURCES GraphicsManager.cpp DEPENDS r-engine-resources SFML::Graphics)
    rengine_add_module(input SOURCES InputManager.cpp DEPENDS r-engine-graphics SFML::Window)
    rengine_add_module(audio SOURCES SoundManager.cpp DEPENDS r-engine-resources SFML::Audio)
endif()
