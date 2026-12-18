cmake_minimum_required(VERSION 3.20)
project(calculator_project VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(calculator_core
    include/calculator.hpp
    include/calculator_session.hpp
    include/parser.hpp
    include/operation.hpp
    include/operation_registry.hpp
    include/builtin_operation.hpp
    include/formula_operation.hpp
    include/formula_storage.hpp
    src/calculator.cpp
    src/calculator_session.cpp
    src/operation_registry.cpp
    src/parser.cpp
    src/operation.cpp
    src/builtin_operation.cpp
    src/formula_operation.cpp
    src/formula_storage.cpp
)
target_include_directories(calculator_core PUBLIC include)
target_compile_definitions(calculator_core PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
if(MSVC)
    target_compile_options(calculator_core PUBLIC /utf-8 /W4)
else()
    target_compile_options(calculator_core PUBLIC -Wall -Wextra -Wpedantic)
endif()

include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/LocalQt.cmake" OPTIONAL)
find_package(Qt6 REQUIRED COMPONENTS Widgets)

qt_add_executable(calculator_project WIN32
    include/gui/calculator_window.hpp
    include/gui/calculator_panel.hpp
    include/gui/operations_panel.hpp
    include/gui/controls.hpp
    src/main.cpp
    src/gui/calculator_window.cpp
    src/gui/calculator_panel.cpp
    src/gui/operations_panel.cpp
)
set_target_properties(calculator_project PROPERTIES AUTOMOC ON)
target_link_libraries(calculator_project PRIVATE calculator_core Qt6::Widgets)

get_filename_component(compiler_bin "${CMAKE_CXX_COMPILER}" DIRECTORY)
add_custom_command(TARGET calculator_project POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E env "PATH=${compiler_bin};$ENV{PATH}"
        "$<TARGET_FILE:Qt6::windeployqt>"
        --no-translations --no-opengl-sw "$<TARGET_FILE:calculator_project>"
    COMMENT "Deploying Qt runtime next to calculator_project"
    VERBATIM)
