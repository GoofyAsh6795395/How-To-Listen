cmake_minimum_required(VERSION 3.20)

project(HowToListen LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

add_executable(HowToListen
    Src/main.c
    Src/Audio/io_osx.c
    Src/Audio/playback_osx.c
    Src/Audio/audio.h
)

find_library(COREFOUNDATION CoreFoundation REQUIRED)
find_library(AUDIOTOOLBOX AudioToolbox REQUIRED)

target_link_libraries(HowToListen PRIVATE
    ${COREFOUNDATION}
    ${AUDIOTOOLBOX}
)