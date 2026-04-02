cmake_minimum_required(VERSION 3.10)
project(To_Do_List_REST_API)

set(CMAKE_CXX_STANDARD 20) # Changed to C++20 for modern features

if (WIN32)
    add_compile_definitions(_WIN32_WINNT=0x0A00)
endif()

add_executable(todo_server main.cpp)

if (WIN32)
    target_link_libraries(todo_server ws2_32)
endif()