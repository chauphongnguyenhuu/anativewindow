cmake_minimum_required(VERSION 3.22.1)
project(native_app C CXX)

add_library(native_app_glue STATIC
    ${ANDROID_NDK}/sources/android/native_app_glue/android_native_app_glue.c
)
target_include_directories(native_app_glue PUBLIC
    ${ANDROID_NDK}/sources/android/native_app_glue
)

add_library(native_app SHARED
    main.cpp
)
target_link_libraries(native_app
    PRIVATE
        -Wl,--whole-archive native_app_glue -Wl,--no-whole-archive
        native_app_glue
        log
        android
        EGL
        GLESv3
)

