cmake_minimum_required(VERSION 3.22)
project(test_smoke CXX)

add_executable(test_smoke test_smoke.cpp)
target_include_directories(test_smoke PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(test_smoke winmap_json)

add_test(NAME test_smoke UNIT_TESTS COMMAND test_smoke)