cmake_minimum_required(VERSION 3.21)

project(ShellGenerator VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)

set(SHADER_FILES
    ${CMAKE_CURRENT_SOURCE_DIR}/shaders/vertex.glsl
    ${CMAKE_CURRENT_SOURCE_DIR}/shaders/fragment.glsl
    ${CMAKE_CURRENT_SOURCE_DIR}/shaders/bg_vertex.glsl
    ${CMAKE_CURRENT_SOURCE_DIR}/shaders/bg_fragment.glsl
)

set(ASSET_FILES
    ${CMAKE_CURRENT_SOURCE_DIR}/assets/background.png
    ${CMAKE_CURRENT_SOURCE_DIR}/assets/shell_exterior.png
    ${CMAKE_CURRENT_SOURCE_DIR}/assets/shell_interior.png
)

find_package(Qt6 REQUIRED COMPONENTS
    Widgets
    OpenGL
    OpenGLWidgets
)

add_executable(ShellGenerator
    src/main.cpp
    src/MainWindow.cpp
    src/Renderer.cpp
    src/ShellModel.cpp

    include/MainWindow.h
    include/Renderer.h
    include/ShellModel.h
)

set(SHADER_OUTPUT_DIR "${CMAKE_CURRENT_BINARY_DIR}/shaders")
set(COPIED_SHADERS "")

foreach(SHADER_FILE IN LISTS SHADER_FILES)
    get_filename_component(SHADER_NAME "${SHADER_FILE}" NAME)
    set(COPIED_SHADER "${SHADER_OUTPUT_DIR}/${SHADER_NAME}")

    add_custom_command(
        OUTPUT "${COPIED_SHADER}"
        COMMAND ${CMAKE_COMMAND} -E make_directory "${SHADER_OUTPUT_DIR}"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${SHADER_FILE}"
                "${COPIED_SHADER}"
        DEPENDS "${SHADER_FILE}"
        COMMENT "Copying shader ${SHADER_NAME}"
    )

    list(APPEND COPIED_SHADERS "${COPIED_SHADER}")
endforeach()

set(ASSET_OUTPUT_DIR "${CMAKE_CURRENT_BINARY_DIR}/assets")
set(COPIED_ASSETS "")

foreach(ASSET_FILE IN LISTS ASSET_FILES)
    get_filename_component(ASSET_NAME "${ASSET_FILE}" NAME)
    set(COPIED_ASSET "${ASSET_OUTPUT_DIR}/${ASSET_NAME}")

    add_custom_command(
        OUTPUT "${COPIED_ASSET}"
        COMMAND ${CMAKE_COMMAND} -E make_directory "${ASSET_OUTPUT_DIR}"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${ASSET_FILE}"
                "${COPIED_ASSET}"
        DEPENDS "${ASSET_FILE}"
        COMMENT "Copying asset ${ASSET_NAME}"
    )

    list(APPEND COPIED_ASSETS "${COPIED_ASSET}")
endforeach()

add_custom_target(copy_shaders DEPENDS ${COPIED_SHADERS} ${COPIED_ASSETS})
add_dependencies(ShellGenerator copy_shaders)

target_include_directories(ShellGenerator PRIVATE include)

target_link_libraries(ShellGenerator PRIVATE
    Qt6::Widgets
    Qt6::OpenGL
    Qt6::OpenGLWidgets
)
