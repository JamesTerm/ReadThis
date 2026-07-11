cmake_minimum_required(VERSION 3.16)
project(ReadThis LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(ReadThis WIN32
    src/main.cpp
    src/edge_tts.cpp
    src/audio_player.cpp
    src/config.cpp
    src/utils.cpp
    src/app.manifest
    src/app.rc
)

target_link_libraries(ReadThis PRIVATE
    winhttp
    winmm
    comctl32
    ole32
    rpcrt4
)

target_compile_definitions(ReadThis PRIVATE
    UNICODE
    _UNICODE
    WIN32_LEAN_AND_MEAN
    NOMINMAX
)
