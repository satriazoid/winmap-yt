cmake_minimum_required(VERSION 3.22)
project(winmap CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# --- Dear ImGui ---
set(IMGUI_DIR "${CMAKE_SOURCE_DIR}/third_party/imgui")
if(NOT EXISTS "${IMGUI_DIR}/imgui.cpp")
    message(FATAL_ERROR "Dear ImGui not found at ${IMGUI_DIR}. Run scripts/fetch-deps.ps1 first.")
endif()

add_library(imgui STATIC
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/backends/imgui_impl_win32.cpp
    ${IMGUI_DIR}/backends/imgui_impl_dx11.cpp
)
target_include_directories(imgui PUBLIC ${IMGUI_DIR} ${IMGUI_DIR}/backends)

# --- miniz (zip) ---
add_library(miniz STATIC third_party/miniz/miniz.c)
target_include_directories(miniz PUBLIC third_party/miniz)

# --- libmpv (imported) ---
set(MPV_DIR "${CMAKE_SOURCE_DIR}/third_party/mpv")
if(NOT EXISTS "${MPV_DIR}/mpv.lib")
    message(FATAL_ERROR "libmpv not found at ${MPV_DIR}. Run scripts/fetch-deps.ps1 first.")
endif()

add_library(mpv SHARED IMPORTED)
set_target_properties(mpv PROPERTIES
    IMPORTED_IMPLIB "${MPV_DIR}/mpv.lib"
    IMPORTED_LOCATION "${MPV_DIR}/mpv-2.dll"
)
target_include_directories(mpv INTERFACE "${MPV_DIR}/include")

# --- core library (everything except main) ---
add_library(winmap_lib STATIC
    src/app.cpp
    src/config.cpp
    src/mpv.cpp
    src/player.cpp
    src/playlist.cpp
    src/skin.cpp
    src/stb_impl.cpp
    src/ui.cpp
    src/ytdlp.cpp
)
target_include_directories(winmap_lib PUBLIC
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/third_party/stb
)
target_link_libraries(winmap_lib PUBLIC imgui miniz mpv d3d11 dxgi d3dcompiler comdlg32)

# --- executable ---
add_executable(winmap src/main.cpp)
target_link_libraries(winmap PRIVATE winmap_lib)

add_custom_command(TARGET winmap POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${MPV_DIR}/mpv-2.dll"
        "$<TARGET_FILE_DIR:winmap>/mpv-2.dll"
)

# --- tests ---
enable_testing()
add_subdirectory(tests)