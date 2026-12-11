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

get_filename_component(GAME_ACTIVITY_ROOT "${game-activity_DIR}/../../.." ABSOLUTE)
set(GLUE_C_FILE "${GAME_ACTIVITY_ROOT}/prefab/modules/game-activity_static/include/game-activity/native_app_glue/game_activity_native_app_glue.c")

if(NOT EXISTS "${GLUE_C_FILE}")
    file(GLOB_RECURSE GLUE_CANDIDATES "${GAME_ACTIVITY_ROOT}/*game_activity_native_app_glue.c")
    if(GLUE_CANDIDATES)
        list(GET GLUE_CANDIDATES 0 GLUE_C_FILE)
    endif()
endif()

add_library(x1000 SHARED
    android_main.cpp
    "${GLUE_C_FILE}"
)

target_include_directories(x1000 PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${GAME_ACTIVITY_ROOT}/prefab/modules/game-activity_static/include"
)

target_compile_definitions(x1000 PRIVATE
    PLATFORM_ANDROID=1
)

target_link_options(x1000 PRIVATE
    "-Wl,-u,Java_com_google_androidgamesdk_GameActivity_initializeNativeCode"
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
