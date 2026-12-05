cmake_minimum_required(VERSION 3.16)
project(PenguEats VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS src/*.cpp)

add_executable(penguEats ${SOURCES})

target_include_directories(penguEats PRIVATE src)

if(MSVC)
    target_compile_options(penguEats PRIVATE /W4)
else()
    target_compile_options(penguEats PRIVATE -Wall -Wextra -Wpedantic)
endif()