cmake_minimum_required(VERSION 3.20)

# Protocol unit tests (codec, messages, fuzzing, reliability layer).
foreach(name CodecTests MessageTests ConnectionTests)
    add_executable(${name} ${name}.cpp)
    target_link_libraries(${name} PRIVATE r-protocol)
    add_test(NAME ${name} COMMAND ${name})
endforeach()

# Real server + two scripted clients over loopback UDP (no window needed).
add_executable(IntegrationTests IntegrationTests.cpp)
target_link_libraries(IntegrationTests PRIVATE r-type-server-core r-type-client-net)
add_test(NAME IntegrationTests COMMAND IntegrationTests)
set_tests_properties(IntegrationTests PROPERTIES TIMEOUT 60)
