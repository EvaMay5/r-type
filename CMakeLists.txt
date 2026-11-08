cmake_minimum_required(VERSION 3.20)

# OFF builds only the headless server (no SFML needed), e.g. on a server machine.
option(RTYPE_BUILD_CLIENT "Build the SFML client and r-engine-client" ON)
option(RTYPE_BUILD_TESTS "Build the unit tests (run with ctest)" ON)

# Must be set before project(): vcpkg then skips the "client" feature (SFML).
if(RTYPE_BUILD_CLIENT)
    set(VCPKG_MANIFEST_NO_DEFAULT_FEATURES OFF CACHE BOOL "" FORCE)
else()
    set(VCPKG_MANIFEST_NO_DEFAULT_FEATURES ON CACHE BOOL "" FORCE)
endif()

project(rtype LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
if(MSVC)
    add_compile_options(
        /permissive-
        /utf-8
    )
endif()

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "" FORCE)
endif()

add_subdirectory(R-engine)
add_subdirectory(R-type)
if(RTYPE_BUILD_CLIENT)
    add_subdirectory(Block-break)
endif()

if(RTYPE_BUILD_TESTS)
    enable_testing()
endif()
