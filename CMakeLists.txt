cmake_minimum_required(VERSION 3.20)
project(calculator_project LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/LocalQt.cmake" OPTIONAL)
find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_executable(calculator_project WIN32
    src/main.cpp
    src/calculator_window.cpp
    src/calculator.cpp
    src/operation.cpp
    src/parser.cpp
)
target_include_directories(calculator_project PRIVATE include)
target_compile_definitions(calculator_project PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
target_link_libraries(calculator_project PRIVATE Qt6::Widgets)
if(MSVC)
    target_compile_options(calculator_project PRIVATE /utf-8)
endif()

get_filename_component(compiler_bin "${CMAKE_CXX_COMPILER}" DIRECTORY)
add_custom_command(TARGET calculator_project POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E env "PATH=${compiler_bin};$ENV{PATH}"
        "$<TARGET_FILE:Qt6::windeployqt>"
        --no-translations --no-opengl-sw "$<TARGET_FILE:calculator_project>"
    VERBATIM)
