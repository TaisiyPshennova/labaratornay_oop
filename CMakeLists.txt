cmake_minimum_required(VERSION 3.16)
project(phonebook CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(MSVC)
    add_compile_options(/utf-8)   # в исходниках русские строки в UTF-8
endif()

# Ядро без Qt: контакт, проверка данных, хранение в файле
add_library(core STATIC src/core/Validator.cpp src/core/FileStorage.cpp)
target_include_directories(core PUBLIC src/core)

# Задача 1: консольная версия
add_executable(phonebook_console src/console/main.cpp)
target_link_libraries(phonebook_console core)

# Задача 2: версия с графическим интерфейсом Qt
find_package(Qt6 COMPONENTS Widgets Sql QUIET)
if(Qt6_FOUND)
    set(CMAKE_AUTOMOC ON)
    add_executable(phonebook_gui
        src/gui/main.cpp
        src/gui/MainWindow.cpp
        src/gui/ContactDialog.cpp
        src/gui/PostgresStorage.cpp)
    target_link_libraries(phonebook_gui core Qt6::Widgets Qt6::Sql)
    configure_file(config.ini ${CMAKE_BINARY_DIR}/config.ini COPYONLY)
else()
    message(STATUS "Qt6 не найден, GUI-версия не будет собрана")
endif()
