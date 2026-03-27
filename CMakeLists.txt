cmake_minimum_required(VERSION 3.24)

project(logic_foundry VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(TURING_GAME_ENABLE_WARNINGS "Enable stricter compiler warnings" ON)

function(logic_foundry_apply_warnings target_name)
  if (NOT TURING_GAME_ENABLE_WARNINGS)
    return()
  endif()

  if (MSVC)
    target_compile_options(${target_name} PRIVATE /W4 /permissive-)
  else()
    target_compile_options(${target_name} PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
  endif()
endfunction()

function(logic_foundry_silence_third_party_warnings target_name)
  if (MSVC)
    target_compile_options(${target_name} PRIVATE /W0)
  else()
    target_compile_options(${target_name} PRIVATE -w)
  endif()
endfunction()

find_package(OpenGL REQUIRED)
find_package(SDL2 REQUIRED)

include(FetchContent)

FetchContent_Declare(
  imgui
  GIT_REPOSITORY https://github.com/ocornut/imgui.git
  GIT_TAG v1.90.8
  GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(imgui)

add_library(imgui STATIC
  ${imgui_SOURCE_DIR}/imgui.cpp
  ${imgui_SOURCE_DIR}/imgui_demo.cpp
  ${imgui_SOURCE_DIR}/imgui_draw.cpp
  ${imgui_SOURCE_DIR}/imgui_tables.cpp
  ${imgui_SOURCE_DIR}/imgui_widgets.cpp
  ${imgui_SOURCE_DIR}/backends/imgui_impl_sdl2.cpp
  ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp
)

target_include_directories(imgui PUBLIC
  ${imgui_SOURCE_DIR}
  ${imgui_SOURCE_DIR}/backends
)

target_link_libraries(imgui PUBLIC
  OpenGL::GL
  SDL2::SDL2
)

target_compile_definitions(imgui PUBLIC IMGUI_DISABLE_OBSOLETE_FUNCTIONS)
logic_foundry_silence_third_party_warnings(imgui)

add_executable(logic_foundry
  src/main.cpp
)

target_link_libraries(logic_foundry PRIVATE
  imgui
  OpenGL::GL
  SDL2::SDL2
)

if (TARGET SDL2::SDL2main)
  target_link_libraries(logic_foundry PRIVATE SDL2::SDL2main)
endif()

if (UNIX AND NOT APPLE)
  target_link_libraries(logic_foundry PRIVATE dl pthread)
endif()

logic_foundry_apply_warnings(logic_foundry)

set_target_properties(logic_foundry PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)
