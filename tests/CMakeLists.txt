add_executable(test_vec test_vec.c)
target_link_libraries(test_vec PRIVATE foundation)
add_test(NAME test_vec COMMAND test_vec)

add_executable(test_bitvec test_bitvec.c)
target_link_libraries(test_bitvec PRIVATE foundation)
add_test(NAME test_bitvec COMMAND test_bitvec)
