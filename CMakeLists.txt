cmake_minimum_required(VERSION 3.16)
project(student_sys LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/utf-8)
endif()

set(a_sources
    src/student.cpp
    src/course.cpp
    src/enrollment.cpp
)

set(b_test_sources
    src/grade.cpp
    src/report.cpp
    src/storage.cpp
)

add_executable(student_sys
    main.cpp
    ${a_sources}
    src/input.cpp
    src/menu.cpp
    ${b_test_sources}
)
target_include_directories(student_sys PRIVATE include)

enable_testing()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_a.cpp")
    add_executable(test_a tests/test_a.cpp ${a_sources})
    target_include_directories(test_a PRIVATE include)
    add_test(NAME test_a COMMAND test_a)
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_b.cpp")
    add_executable(test_b tests/test_b.cpp ${b_test_sources})
    target_include_directories(test_b PRIVATE include)
    add_test(NAME test_b COMMAND test_b)
endif()
