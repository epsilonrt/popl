add_executable(popl_test test_main.cpp)
target_link_libraries(popl_test PRIVATE popl)
configure_file(test.conf ${CMAKE_CURRENT_BINARY_DIR}/test.conf COPYONLY)
add_test(NAME popl_test COMMAND popl_test WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
