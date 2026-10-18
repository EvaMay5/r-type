cmake_minimum_required(VERSION 3.20)

set(SERVER_SOURCES
    server/src/Main.cpp
)


add_executable(r-type_server ${SERVER_SOURCES})

target_include_directories(r-type_server
    PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/server/src
    ${CMAKE_CURRENT_SOURCE_DIR}/server/src/components
    ${CMAKE_CURRENT_SOURCE_DIR}/server/src/systems
)

target_link_libraries(r-type_server PRIVATE r-engine)

set(CLIENT_SOURCES
    client/src/Main.cpp
)

add_executable(r-type_client ${CLIENT_SOURCES})

target_include_directories(r-type_client
    PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/client/src
    ${CMAKE_CURRENT_SOURCE_DIR}/client/src/components
    ${CMAKE_CURRENT_SOURCE_DIR}/client/src/systems
)

target_link_libraries(r-type_client PRIVATE r-engine)
