cmake_minimum_required(VERSION 3.20)

add_library(r-engine STATIC
    src/Engine.cpp
)

set_target_properties(r-engine PROPERTIES CXX_STANDARD 20)

target_include_directories(r-engine PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)
