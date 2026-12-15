cmake_minimum_required(VERSION 3.22.1)
project(mythicbrawl LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_compile_options(-Wall -Wextra -Wpedantic)

get_filename_component(SRC_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../../../../src" ABSOLUTE)

# NativeActivity app glue bundled in Android NDK
add_library(native_app_glue STATIC
    "${ANDROID_NDK}/sources/android/native_app_glue/android_native_app_glue.c"
)
target_include_directories(native_app_glue PUBLIC
    "${ANDROID_NDK}/sources/android/native_app_glue"
)

add_library(mythicbrawl SHARED
    "${SRC_ROOT}/core/input.cpp"
    "${SRC_ROOT}/core/sim.cpp"
    "${SRC_ROOT}/game/roster.cpp"
    "${SRC_ROOT}/net/net_packet.cpp"
    "${SRC_ROOT}/render/render_types.cpp"
    "${SRC_ROOT}/render/gles_renderer.cpp"
    "${SRC_ROOT}/platform_android/touch_controls.cpp"
    "${SRC_ROOT}/platform_android/android_app.cpp"
    native_main.cpp
)

find_library(log-lib log)
find_library(android-lib android)
find_library(egl-lib EGL)
find_library(gles-lib GLESv3)

target_include_directories(mythicbrawl PRIVATE
    "${SRC_ROOT}"
    "${ANDROID_NDK}/sources/android/native_app_glue"
)

# Export ANativeActivity_onCreate for NativeActivity
set_target_properties(mythicbrawl PROPERTIES
    LINK_FLAGS "-u ANativeActivity_onCreate"
)

target_link_libraries(mythicbrawl
    native_app_glue
    ${log-lib}
    ${android-lib}
    ${egl-lib}
    ${gles-lib}
)
