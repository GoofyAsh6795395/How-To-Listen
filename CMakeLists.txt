cmake_minimum_required(VERSION 3.20)

project(HowToListen LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

add_executable(HowToListen
    Src/main.c
    Src/Audio/io_osx.c
    Src/Audio/playback_osx.c
    Src/Audio/audio.h
    Src/DSP/dsp.h
    Src/DSP/dsp_osx.c
    Src/DSP/smooth.h
    Src/DSP/dsp.c
)

get_target_property(SOURCES HowToListen SOURCES)

source_group(
    TREE "${CMAKE_CURRENT_SOURCE_DIR}/Src"
    PREFIX "Src"
    FILES ${SOURCES}
)

find_library(COREFOUNDATION CoreFoundation REQUIRED)
find_library(AUDIOTOOLBOX AudioToolbox REQUIRED)
find_library(ACCELERATE Accelerate REQUIRED)

target_link_libraries(HowToListen PRIVATE
    ${COREFOUNDATION}
    ${AUDIOTOOLBOX}
    ${ACCELERATE}
)
