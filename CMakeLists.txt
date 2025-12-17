cmake_minimum_required(VERSION 3.16)
project(dplay VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(PkgConfig REQUIRED)
pkg_check_modules(FTXUI REQUIRED IMPORTED_TARGET ftxui)

include_directories(${CMAKE_SOURCE_DIR}/include)

set(SOURCES
    src/main.cpp
    src/audio/audio_player.cpp
    src/audio/playlist.cpp
    src/ui/player_ui.cpp
    src/ui/components.cpp
    src/parser/lrc_parser.cpp
    src/utils/file_utils.cpp
)

add_executable(dplay ${SOURCES})

target_link_libraries(dplay 
    PRIVATE 
    PkgConfig::FTXUI
    OpenSLES
    pthread
)

install(TARGETS dplay DESTINATION bin)