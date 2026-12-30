cmake_minimum_required(VERSION 3.16)
project(multi_audio_broadcast CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

# ---------- spdlog (header-only) ----------
FetchContent_Declare(
    spdlog
    GIT_REPOSITORY https://github.com/gabime/spdlog.git
    GIT_TAG        v1.15.1
    GIT_SHALLOW    TRUE
)
set(SPDLOG_HEADER_ONLY ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(spdlog)

# ---------- raylib ----------
FetchContent_Declare(
    raylib
    GIT_REPOSITORY https://github.com/raysan5/raylib.git
    GIT_TAG        5.5
    GIT_SHALLOW    TRUE
)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES    OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(raylib)

# ---------- executable ----------
if(WIN32)
    add_executable(multi_audio_broadcast WIN32
        src/main.cpp
        src/core/broadcaster.cpp
        src/gui/ui.cpp
        src/utils/logger.cpp
        app.rc
    )
    target_sources(multi_audio_broadcast PRIVATE app.rc)
else()
    add_executable(multi_audio_broadcast
        src/main.cpp
        src/core/broadcaster.cpp
        src/gui/ui.cpp
        src/utils/logger.cpp
    )
endif()

target_include_directories(multi_audio_broadcast PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/src/deps
)

target_link_libraries(multi_audio_broadcast PRIVATE
    raylib
    spdlog::spdlog
)

if(UNIX AND NOT APPLE)
    target_link_libraries(multi_audio_broadcast PRIVATE dl pthread)
endif()