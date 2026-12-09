cmake_minimum_required(VERSION 3.21)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)

project(NovaMenu VERSION 1.0.0)

add_library(${PROJECT_NAME} SHARED
    src/hooks.cpp
    src/ui.cpp
)

if (NOT DEFINED ENV{GEODE_SDK})
    message(FATAL_ERROR "No se encontro el SDK de Geode. Define la variable GEODE_SDK.")
endif()
add_subdirectory($ENV{GEODE_SDK} ${CMAKE_CURRENT_BINARY_DIR}/geode)

# Fuente de la interfaz (viene en el repositorio de Dear ImGui, licencia Apache 2.0)
set(NOVA_FONT ${CMAKE_CURRENT_SOURCE_DIR}/resources/Roboto-Medium.ttf)
if (NOT EXISTS ${NOVA_FONT})
    file(DOWNLOAD
        https://raw.githubusercontent.com/ocornut/imgui/v1.92.3/misc/fonts/Roboto-Medium.ttf
        ${NOVA_FONT}
        STATUS NOVA_FONT_STATUS
    )
    list(GET NOVA_FONT_STATUS 0 NOVA_FONT_CODE)
    if (NOT NOVA_FONT_CODE EQUAL 0)
        file(REMOVE ${NOVA_FONT})
        message(FATAL_ERROR "No se pudo descargar la fuente: ${NOVA_FONT_STATUS}")
    endif()
endif()

set(IMGUI_VERSION "v1.92.3")
# Cuando te compile, conviene fijar un commit concreto en lugar de la rama
CPMAddPackage("gh:matcool/gd-imgui-cocos#geode")
target_link_libraries(${PROJECT_NAME} imgui-cocos)

if (MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE /utf-8)
endif()

setup_geode_mod(${PROJECT_NAME})
