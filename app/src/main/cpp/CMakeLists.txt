cmake_minimum_required(VERSION 3.22.1)
project(delvehollow LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(APP_GLUE_DIR ${ANDROID_NDK}/sources/android/native_app_glue)
add_library(native_app_glue STATIC ${APP_GLUE_DIR}/android_native_app_glue.c)
target_include_directories(native_app_glue PUBLIC ${APP_GLUE_DIR})

# Einstiegspunkt der NativeActivity darf nicht wegoptimiert werden
set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} -u ANativeActivity_onCreate")

# ab 1.50: Ogg-Vorbis-Decoder für die Musik (stb_vorbis, gemeinfrei/MIT, als C übersetzt)
add_library(delvehollow SHARED android_main.cpp third_party/stb_vorbis.c)
set_source_files_properties(third_party/stb_vorbis.c PROPERTIES COMPILE_FLAGS "-w")
target_include_directories(delvehollow PRIVATE core)
# Gelände-Mathematik soll auf jedem Gerät bitgleich rechnen (keine zusammengefassten Multiplikationen/Additionen, wie in Java)
target_compile_options(delvehollow PRIVATE -ffp-contract=off)
target_link_libraries(delvehollow native_app_glue EGL GLESv3 android log aaudio)
# ab 1.73: 16-KB-Speicherseiten (Pflicht für Google Play ab Android 15; mit NDK 26 noch nicht von selbst)
target_link_options(delvehollow PRIVATE "-Wl,-z,max-page-size=16384")
