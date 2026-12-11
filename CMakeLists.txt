# =============================================================================
#  Principles of Computer Programming (2440099)
#  Course starter project.
#
#  Students normally do NOT need to edit this file until Project 2, when they
#  add their own source files to COURSE_CORE_SOURCES below.
# =============================================================================
cmake_minimum_required(VERSION 3.20)

project(cpp_course_starter
        VERSION 0.1.0
        DESCRIPTION "Starter project for the freshman C++ course"
        LANGUAGES CXX)

# ---------------------------------------------------------------------------
# Language level.  This course uses C++14 and NOTHING newer.
# ---------------------------------------------------------------------------
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)          # -std=c++14, not -std=gnu++14

# Put all binaries in one predictable place.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# Generate compile_commands.json so clangd / IntelliSense work out of the box.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ---------------------------------------------------------------------------
# Options
# ---------------------------------------------------------------------------
option(COURSE_ENABLE_SANITIZERS "Build with AddressSanitizer + UndefinedBehaviorSanitizer" ON)
option(COURSE_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)

# ---------------------------------------------------------------------------
# An INTERFACE target that carries the course's compiler settings.
# Every real target links to it, so the flags stay in exactly one place.
# ---------------------------------------------------------------------------
add_library(course_flags INTERFACE)

if(MSVC)
    target_compile_options(course_flags INTERFACE /W4 /permissive-)
    if(COURSE_WARNINGS_AS_ERRORS)
        target_compile_options(course_flags INTERFACE /WX)
    endif()
    if(COURSE_ENABLE_SANITIZERS)
        target_compile_options(course_flags INTERFACE $<$<CONFIG:Debug>:/fsanitize=address>)
    endif()
else()
    target_compile_options(course_flags INTERFACE
        -Wall
        -Wextra
        -Wpedantic
        -Wshadow             # a local name hiding an outer one - very common freshman bug
        -Wnon-virtual-dtor    # deleting through a base pointer without a virtual dtor
        -Wuninitialized
        -Wreturn-type
    )
    if(COURSE_WARNINGS_AS_ERRORS)
        target_compile_options(course_flags INTERFACE -Werror)
    endif()

    # Sanitizers: the single most valuable teaching tool in a pointers course.
    # ASan catches use-after-free, buffer overrun, double free, leaks.
    # UBSan catches signed overflow, bad shifts, null deref, bad casts.
    if(COURSE_ENABLE_SANITIZERS)
        target_compile_options(course_flags INTERFACE
            $<$<CONFIG:Debug>:-fsanitize=address,undefined>
            $<$<CONFIG:Debug>:-fno-omit-frame-pointer>
            $<$<CONFIG:Debug>:-fno-sanitize-recover=all>)
        target_link_options(course_flags INTERFACE
            $<$<CONFIG:Debug>:-fsanitize=address,undefined>)
    endif()
endif()

# ---------------------------------------------------------------------------
# course_core  -  the student's own code lives here.
#
#  >>> ADD YOUR NEW .cpp FILES TO THIS LIST <<<
# ---------------------------------------------------------------------------
set(COURSE_CORE_SOURCES
    src/platform.cpp
    src/piece.cpp
    src/board.cpp
    src/score.cpp
    src/game.cpp
    src/console.cpp
    src/high_scores.cpp
)

add_library(course_core STATIC ${COURSE_CORE_SOURCES})
target_include_directories(course_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(course_core PUBLIC course_flags)

# ---------------------------------------------------------------------------
# The game executable
# ---------------------------------------------------------------------------
add_executable(game src/main.cpp)
target_link_libraries(game PRIVATE course_core)

# ---------------------------------------------------------------------------
# Tests
# ---------------------------------------------------------------------------
enable_testing()
add_subdirectory(tests)
