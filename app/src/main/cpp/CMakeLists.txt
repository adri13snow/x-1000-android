cmake_minimum_required(VERSION 3.22.1)
project("x1000_android" LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

find_package(game-activity REQUIRED CONFIG)
find_library(LOG_LIB log)
find_library(ANDROID_LIB android)
find_library(GLES_LIB GLESv3)
find_library(EGL_LIB EGL)
find_library(AAUDIO_LIB aaudio)
find_library(OPENSLES_LIB OpenSLES)
find_library(AMIDI_LIB amidi REQUIRED)

add_library(x1000 SHARED
    android_main.cpp
)

target_include_directories(x1000 PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}"
)

target_compile_definitions(x1000 PRIVATE
    PLATFORM_ANDROID=1
)

target_link_libraries(x1000 PRIVATE
    -Wl,--whole-archive
    game-activity::game-activity
    -Wl,--no-whole-archive
    ${LOG_LIB}
    ${ANDROID_LIB}
    ${GLES_LIB}
    ${EGL_LIB}
    ${AAUDIO_LIB}
    ${OPENSLES_LIB}
    ${AMIDI_LIB}
)
