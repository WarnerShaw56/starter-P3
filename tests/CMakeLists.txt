# Each test file becomes its own executable and its own ctest entry.
# Add a line here when you add a new test file.

function(course_add_test test_name)
    add_executable(${test_name} ${test_name}.cpp)
    target_link_libraries(${test_name} PRIVATE course_core)
    add_test(NAME ${test_name} COMMAND ${test_name})
    # Report leaks as failures, and print a readable stack trace.
    set_tests_properties(${test_name} PROPERTIES
        ENVIRONMENT "ASAN_OPTIONS=detect_leaks=1:abort_on_error=0;UBSAN_OPTIONS=print_stacktrace=1")
endfunction()

course_add_test(test_piece)
course_add_test(test_board)
course_add_test(test_high_scores)
course_add_test(test_score)
course_add_test(test_game)
course_add_test(test_console)
