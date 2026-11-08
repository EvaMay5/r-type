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
#   r-engine-scripting  ScriptManager (Lua scripts)                Lua, sol2
#   r-engine-scripting-client  Lua bindings of the SFML modules    scripting, graphics, input, audio
#   r-engine-scene      SceneManager (JSON scenes and prefabs)     nlohmann-json
#   r-engine-scene-client  Scene readers of the SFML modules       scene, graphics, audio

# Adds r-engine-<name> from modules/<name>/src, with its subfolders as include dirs.
function(rengine_add_module name)
    cmake_parse_arguments(MOD "" "" "SOURCES;DEPENDS" ${ARGN})
    set(root ${CMAKE_CURRENT_SOURCE_DIR}/modules/${name}/src)
    list(TRANSFORM MOD_SOURCES PREPEND ${root}/)
    add_library(r-engine-${name} STATIC ${MOD_SOURCES})
    set_target_properties(r-engine-${name} PROPERTIES CXX_STANDARD 20)
    target_include_directories(r-engine-${name} PUBLIC
        ${root} ${root}/components ${root}/systems ${root}/events ${root}/behaviors ${root}/settings)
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

# ---- Scripting module ----

find_package(Lua REQUIRED)
find_package(sol2 CONFIG REQUIRED)

rengine_add_module(scripting SOURCES ScriptManager.cpp DEPENDS sol2::sol2 ${LUA_LIBRARIES})
target_include_directories(r-engine-scripting PUBLIC ${LUA_INCLUDE_DIR})
# Public: every file including sol must see the same configuration.
target_compile_definitions(r-engine-scripting PUBLIC SOL_ALL_SAFETIES_ON=1)

# ---- Scene module ----

find_package(nlohmann_json CONFIG REQUIRED)

rengine_add_module(scene SOURCES SceneManager.cpp CoreSceneBindings.cpp
    DEPENDS nlohmann_json::nlohmann_json)

# ---- SFML modules (not needed by a headless server) ----

if(RTYPE_BUILD_CLIENT)
    find_package(SFML 3 COMPONENTS Graphics Window Audio System CONFIG REQUIRED)

    rengine_add_module(resources SOURCES ResourceManager.cpp DEPENDS SFML::Graphics SFML::Audio)
    rengine_add_module(graphics SOURCES GraphicsManager.cpp settings/ColorBlindFilter.cpp DEPENDS r-engine-resources SFML::Graphics)
    rengine_add_module(input SOURCES InputManager.cpp DEPENDS r-engine-graphics SFML::Window)
    rengine_add_module(audio SOURCES SoundManager.cpp DEPENDS r-engine-resources SFML::Audio)

    # Lua bindings of the SFML modules, apart so r-engine-scripting stays headless.
    add_library(r-engine-scripting-client STATIC modules/scripting/src/bindings/ClientBindings.cpp)
    set_target_properties(r-engine-scripting-client PROPERTIES CXX_STANDARD 20)
    target_include_directories(r-engine-scripting-client PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/modules/scripting/src/bindings)
    target_link_libraries(r-engine-scripting-client PUBLIC
        r-engine-scripting r-engine-graphics r-engine-input r-engine-audio)

    # Scene readers of the SFML modules, apart so r-engine-scene stays headless.
    add_library(r-engine-scene-client STATIC modules/scene/src/bindings/ClientSceneBindings.cpp)
    set_target_properties(r-engine-scene-client PROPERTIES CXX_STANDARD 20)
    target_include_directories(r-engine-scene-client PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/modules/scene/src/bindings)
    target_link_libraries(r-engine-scene-client PUBLIC
        r-engine-scene r-engine-graphics r-engine-audio)
endif()
