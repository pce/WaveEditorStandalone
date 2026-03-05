cmake_minimum_required(VERSION 3.24)
project(WaveEditorStandalone VERSION 1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# --- DIRECTORIES ---
set(INCLUDE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/include)
set(SRC_DIR ${CMAKE_CURRENT_SOURCE_DIR}/src)

# --- MAIN STANDALONE EDITOR TARGET ---
set(MAIN_SRC_FILES
    ${SRC_DIR}/main.cpp
    ${SRC_DIR}/WaveEditor.cpp
    ${SRC_DIR}/WaveGenerator.cpp
    ${SRC_DIR}/AssetsPanel.cpp
    ${SRC_DIR}/UITheme.cpp
)

# Initialize the executable target early so we can attach properties to it
add_executable(WaveEditorStandalone ${MAIN_SRC_FILES})

# --- DEPENDENCY MANAGEMENT (VCPKG OR FETCHCONTENT) ---
if(NOT CMAKE_TOOLCHAIN_FILE)
    message(STATUS "VCPKG toolchain not detected. Falling back to FetchContent.")
    include(FetchContent)

    # JSON Fallback
    FetchContent_Declare(json GIT_REPOSITORY https://github.com/nlohmann/json.git GIT_TAG v3.11.2)
    FetchContent_MakeAvailable(json)

    # SDL2 Fallback
    FetchContent_Declare(SDL2 GIT_REPOSITORY https://github.com/libsdl-org/SDL.git GIT_TAG SDL2)
    FetchContent_MakeAvailable(SDL2)

    # ImGui Fallback
    FetchContent_Declare(ImGui GIT_REPOSITORY https://github.com/ocornut/imgui.git GIT_TAG v1.91.3)
    FetchContent_MakeAvailable(ImGui)
    add_library(imgui_lib STATIC
        ${imgui_SOURCE_DIR}/imgui.cpp
        ${imgui_SOURCE_DIR}/imgui_draw.cpp
        ${imgui_SOURCE_DIR}/imgui_widgets.cpp
        ${imgui_SOURCE_DIR}/imgui_tables.cpp
    )
    target_include_directories(imgui_lib PUBLIC ${imgui_SOURCE_DIR})
    set(IMGUI_BACKEND_DIR ${imgui_SOURCE_DIR}/backends)
    add_library(imgui::imgui ALIAS imgui_lib)

    # Raylib Fallback
    FetchContent_Declare(raylib GIT_REPOSITORY https://github.com/raysan5/raylib.git GIT_TAG master)
    set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(raylib)
else()
    # vcpkg-based discovery
    find_package(nlohmann_json CONFIG REQUIRED)
    find_package(SDL2 CONFIG REQUIRED)
    find_package(imgui CONFIG REQUIRED)
    find_package(raylib CONFIG REQUIRED)

    # Locate ImGui backends in vcpkg
    get_target_property(IMGUI_INCLUDE_DIR imgui::imgui INTERFACE_INCLUDE_DIRECTORIES)
    find_path(IMGUI_BACKEND_DIR imgui_impl_sdl2.cpp
        PATHS ${IMGUI_INCLUDE_DIR}/../bindings ${IMGUI_INCLUDE_DIR}/backends ${IMGUI_INCLUDE_DIR}
        REQUIRED
    )
endif()

# --- MINIAUDIO (Header-only) ---
include(FetchContent)
FetchContent_Declare(miniaudio GIT_REPOSITORY https://github.com/mackron/miniaudio.git GIT_TAG master)
FetchContent_MakeAvailable(miniaudio)
target_include_directories(WaveEditorStandalone PRIVATE ${miniaudio_SOURCE_DIR})

# --- OPENGL ---
find_package(OpenGL REQUIRED)

# --- CONFIGURE MAIN TARGET ---
target_sources(WaveEditorStandalone PRIVATE
    ${IMGUI_BACKEND_DIR}/imgui_impl_sdl2.cpp
    ${IMGUI_BACKEND_DIR}/imgui_impl_opengl3.cpp
)

target_include_directories(WaveEditorStandalone PRIVATE
    ${INCLUDE_DIR}
    ${IMGUI_BACKEND_DIR}
)

target_link_libraries(WaveEditorStandalone PRIVATE
    imgui::imgui
    SDL2::SDL2
    $<$<OR:$<PLATFORM_ID:Windows>,$<PLATFORM_ID:Linux>>:SDL2::SDL2main>
    $<$<PLATFORM_ID:Windows>:imm32 winmm version>
    $<$<PLATFORM_ID:Linux>:dl>
    OpenGL::GL
    nlohmann_json::nlohmann_json
)

# --- RAYLIB EXAMPLE TARGET ---
set(RAYLIB_EXAMPLE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/examples/raylib)
add_executable(UpnRaylibExample ${RAYLIB_EXAMPLE_DIR}/upn_example_raylib.cpp)

target_include_directories(UpnRaylibExample PRIVATE
    ${INCLUDE_DIR}
    ${RAYLIB_EXAMPLE_DIR}/include
)

target_link_libraries(UpnRaylibExample PRIVATE raylib nlohmann_json::nlohmann_json)

# --- SYSTEM FRAMEWORKS (APPLE) ---
if(APPLE)
    find_library(COREAUDIO_FRAMEWORK CoreAudio)
    find_library(AUDIOTOOLBOX_FRAMEWORK AudioToolbox)
    find_library(COCOA_FRAMEWORK Cocoa)
    find_library(IOKIT_FRAMEWORK IOKit)
    find_library(COREVIDEO_FRAMEWORK CoreVideo)
    set(APPLE_LIBS ${COREAUDIO_FRAMEWORK} ${AUDIOTOOLBOX_FRAMEWORK} ${COCOA_FRAMEWORK} ${IOKIT_FRAMEWORK} ${COREVIDEO_FRAMEWORK})
    target_link_libraries(WaveEditorStandalone PRIVATE ${APPLE_LIBS})
    target_link_libraries(UpnRaylibExample PRIVATE ${APPLE_LIBS})
endif()

# --- COMPILER TWEAKS ---
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang" OR CMAKE_CXX_COMPILER_ID MATCHES "GNU")
    target_compile_options(WaveEditorStandalone PRIVATE -Wno-c23-extensions)
    target_compile_options(UpnRaylibExample PRIVATE -Wno-c23-extensions)
endif()

# --- POST-BUILD ASSETS ---
add_custom_command(TARGET WaveEditorStandalone POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:WaveEditorStandalone>/sounds
    COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:WaveEditorStandalone>/presets
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    ${CMAKE_CURRENT_SOURCE_DIR}/sounds
    $<TARGET_FILE_DIR:WaveEditorStandalone>/sounds
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    ${CMAKE_CURRENT_SOURCE_DIR}/presets
    $<TARGET_FILE_DIR:WaveEditorStandalone>/presets
)

message(STATUS "Configured WaveEditor. Vcpkg: ${CMAKE_TOOLCHAIN_FILE}")
