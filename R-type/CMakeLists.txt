cmake_minimum_required(VERSION 3.20)

set(SOURCES
    src/Main.cpp
    src/NetworkTest.cpp
)

add_executable(r-type ${SOURCES})

target_include_directories(r-type
    PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/src/components
    ${CMAKE_CURRENT_SOURCE_DIR}/src/systems
)
target_link_libraries(r-type PRIVATE r-engine)

# `cmake --build build --target run` launches the game from R-type/ so the
# relative `assets/` root resolves.
add_custom_target(run r-type
    USES_TERMINAL
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
)
