cmake_minimum_required(VERSION 3.16)
project(phonebook CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(MSVC)
    add_compile_options(/utf-8)
endif()

add_library(core STATIC src/core/Validator.cpp src/core/FileStorage.cpp)
target_include_directories(core PUBLIC src/core)

add_executable(phonebook_console src/console/main.cpp)
target_link_libraries(phonebook_console core)
