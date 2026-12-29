cmake_minimum_required(VERSION 3.16)
project(PenguEats VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS src/*.cpp)
set(CORE_SOURCES ${SOURCES})
list(FILTER CORE_SOURCES EXCLUDE REGEX "src/main\\.cpp$")

add_library(penguEats_core STATIC ${CORE_SOURCES})
target_include_directories(penguEats_core PUBLIC src)

add_executable(penguEats src/main.cpp)
target_link_libraries(penguEats PRIVATE penguEats_core)

if(MSVC)
    target_compile_options(penguEats_core PRIVATE /W4)
    target_compile_options(penguEats PRIVATE /W4)
else()
    target_compile_options(penguEats_core PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(penguEats PRIVATE -Wall -Wextra -Wpedantic)
endif()

option(BUILD_TESTS "Build Catch2 unit tests" ON)
if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()