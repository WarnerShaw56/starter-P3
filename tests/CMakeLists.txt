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

# Linux / WSL accepts game controls on standard input.
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    find_package(Python3 COMPONENTS Interpreter QUIET)
    if(Python3_Interpreter_FOUND)
        add_test(NAME test_score_session
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/test_score_session.py"
                    "$<TARGET_FILE:game>")
        set_tests_properties(test_score_session PROPERTIES TIMEOUT 25
            ENVIRONMENT "ASAN_OPTIONS=detect_leaks=1;UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1")
    endif()
endif()
