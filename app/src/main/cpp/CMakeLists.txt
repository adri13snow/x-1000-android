cmake_minimum_required(VERSION 3.22.1)
project("x1000_android" LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

find_package(game-activity REQUIRED CONFIG)
find_library(LOG_LIB log REQUIRED)
find_library(ANDROID_LIB android REQUIRED)
find_library(GLES_LIB GLESv3 REQUIRED)
find_library(EGL_LIB EGL REQUIRED)
find_library(AAUDIO_LIB aaudio REQUIRED)
find_library(OPENSLES_LIB OpenSLES REQUIRED)
find_library(AMIDI_LIB amidi REQUIRED)

add_library(x1000 SHARED
    android_main.cpp
    AudioEngine.cpp
)

target_include_directories(x1000 PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}"
)

target_compile_definitions(x1000 PRIVATE
    PLATFORM_ANDROID=1
)

target_link_options(x1000 PRIVATE
    "-Wl,-u,Java_com_google_androidgamesdk_GameActivity_initializeNativeCode"
)

set(GAME_ACTIVITY_TARGET "")
if(TARGET game-activity::game-activity_static)
    set(GAME_ACTIVITY_TARGET game-activity::game-activity_static)
elseif(TARGET game-activity::game-activity)
    set(GAME_ACTIVITY_TARGET game-activity::game-activity)
endif()

target_link_libraries(x1000 PRIVATE
    -Wl,--whole-archive
    ${GAME_ACTIVITY_TARGET}
    -Wl,--no-whole-archive
    ${LOG_LIB}
    ${ANDROID_LIB}
    ${GLES_LIB}
    ${EGL_LIB}
    ${AAUDIO_LIB}
    ${OPENSLES_LIB}
    ${AMIDI_LIB}
)
