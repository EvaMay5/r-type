cmake_minimum_required(VERSION 3.20)

foreach(test SerialTests ConnectionTests NetworkTests)
    add_executable(${test} ${test}.cpp)
    target_link_libraries(${test} PRIVATE r-engine)
    add_test(NAME ${test} COMMAND ${test})
endforeach()
