add_executable(test_config test_config.cpp)
target_link_libraries(test_config PRIVATE winmap_lib)

add_test(NAME test_config COMMAND test_config)