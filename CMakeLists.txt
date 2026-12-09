cmake_minimum_required(VERSION 3.21)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)

project(NovaMenu VERSION 1.0.0)

add_library(${PROJECT_NAME} SHARED
    src/hooks.cpp
    src/menu.cpp
)

if (NOT DEFINED ENV{GEODE_SDK})
    message(FATAL_ERROR "No se encontro el SDK de Geode. Define la variable GEODE_SDK.")
endif()
add_subdirectory($ENV{GEODE_SDK} ${CMAKE_CURRENT_BINARY_DIR}/geode)

if (MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE /utf-8)
endif()

setup_geode_mod(${PROJECT_NAME})
