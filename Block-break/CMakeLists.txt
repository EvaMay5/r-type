cmake_minimum_required(VERSION 3.20)

# Block Break: a local brick breaker, a second game built on R-Engine (no network).

add_executable(block_break
    src/Main.cpp
    src/BlockBreakBindings.cpp
)

target_include_directories(block_break PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/src/components
    ${CMAKE_CURRENT_SOURCE_DIR}/src/systems
    ${CMAKE_CURRENT_SOURCE_DIR}/src/behaviors
)

target_link_libraries(block_break PRIVATE
    r-engine-graphics r-engine-input r-engine-audio r-engine-scene-client)

add_custom_command(TARGET block_break POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/assets
        $<TARGET_FILE_DIR:block_break>/assets
)
