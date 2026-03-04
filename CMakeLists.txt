cmake_minimum_required(VERSION 3.24)

project(WaveEditorStandalone VERSION 1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Suppress C23 extension warnings from miniaudio
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang" OR CMAKE_CXX_COMPILER_ID MATCHES "GNU")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wno-c23-extensions")
endif()

set(STANDALONE_DIR ${PROJECT_SOURCE_DIR})

# Source files for the standalone app - updated for new src directory
set(SRC_FILES
    ${STANDALONE_DIR}/src/main.cpp
    ${STANDALONE_DIR}/src/WaveEditor.cpp
    ${STANDALONE_DIR}/src/WaveGenerator.cpp
    ${STANDALONE_DIR}/src/AssetsPanel.cpp
)

add_executable(${PROJECT_NAME} ${SRC_FILES})

# Include directories - updated for new include directory
target_include_directories(${PROJECT_NAME} PRIVATE
    ${STANDALONE_DIR}/include
)

include(FetchContent)

# IMGUI
FetchContent_Declare(
    ImGui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG v1.91.3
)
FetchContent_MakeAvailable(ImGui)

# Build ImGui as a separate static library
add_library(imgui STATIC
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
)
target_include_directories(imgui PUBLIC ${imgui_SOURCE_DIR})

# SDL2
FetchContent_Declare(
    SDL2
    GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
    GIT_TAG SDL2
)
FetchContent_MakeAvailable(SDL2)
target_include_directories(${PROJECT_NAME} PRIVATE ${sdl2_SOURCE_DIR}/include)

# Miniaudio
FetchContent_Declare(
    miniaudio
    GIT_REPOSITORY https://github.com/mackron/miniaudio.git
    GIT_TAG master
)
FetchContent_MakeAvailable(miniaudio)
target_include_directories(${PROJECT_NAME} PRIVATE ${miniaudio_SOURCE_DIR})

# ImGui SDL2 and OpenGL backends
target_sources(${PROJECT_NAME} PRIVATE
    ${imgui_SOURCE_DIR}/backends/imgui_impl_sdl2.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp
)
target_include_directories(${PROJECT_NAME} PRIVATE
    ${imgui_SOURCE_DIR}/backends
)

# OpenGL linking
find_package(OpenGL REQUIRED)
target_link_libraries(${PROJECT_NAME} PRIVATE OpenGL::GL)

if (WIN32)
    target_link_libraries(${PROJECT_NAME} PRIVATE opengl32)
elseif (APPLE)
    find_library(OPENGL_FRAMEWORK OpenGL)
    target_link_libraries(${PROJECT_NAME} PRIVATE ${OPENGL_FRAMEWORK})
elseif (UNIX)
    target_link_libraries(${PROJECT_NAME} PRIVATE GL)
endif()

# Link core libraries
target_link_libraries(${PROJECT_NAME} PRIVATE imgui SDL2::SDL2 SDL2::SDL2main)

message(STATUS "Building WaveEditor Standalone (XCode style src/include) with SDL2 and OpenGL")
