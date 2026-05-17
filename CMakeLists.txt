cmake_minimum_required(VERSION 3.10)

project(Proiect)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

include_directories(include)

set(SOURCES
    src/calculator.cpp
    src/comenzi.cpp
    src/date_fisier.cpp
    src/director.cpp
    src/file.cpp
    src/grupa.cpp
    src/permissions.cpp
    src/proiect.cpp
    src/terminal.cpp
    src/utilizator.cpp
    src/logger.cpp
    src/command_factory.cpp
)

find_package(SDL2 REQUIRED)
include_directories(${SDL2_INCLUDE_DIRS})

add_executable(Proiect ${SOURCES})
target_link_libraries(Proiect PRIVATE ${SDL2_LIBRARIES})