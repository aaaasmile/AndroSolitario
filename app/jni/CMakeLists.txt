cmake_minimum_required(VERSION 3.20)

option(INVIDOPRJ "Build Invido" OFF)
option(TRESSETTEPRJ "Build Tressette" OFF)

if(INVIDOPRJ AND TRESSETTEPRJ)
    message(FATAL_ERROR "INVIDOPRJ and TRESSETTEPRJ are exclusive: build one game at a time")
endif()

if(INVIDOPRJ)
    project(invido VERSION 2.3.14 LANGUAGES C CXX)
elseif(TRESSETTEPRJ)
    project(tressette VERSION 3.0.0 LANGUAGES C CXX)
else()
    project(solitario VERSION 3.0.13 LANGUAGES C CXX)
endif()

# armeabi-v7a requires cpufeatures library
# include(AndroidNdkModules)
# android_ndk_import_module_cpufeatures()

message(STATUS "** => Target system is : " ${CMAKE_SYSTEM})

# SDL sources are in a subfolder named "SDL"
add_subdirectory(SDL)

# Compilation of companion libraries
add_subdirectory(SDL_image)
add_subdirectory(SDL_mixer)

if(CMAKE_SYSTEM MATCHES ".*Emscripten.*")
    message(STATUS "=> Target Emscripten for WASM")
    #nothing to do here, sub project will overwrite it
endif()

add_subdirectory(SDL_ttf)

# Your game and its CMakeLists.txt are in a subfolder named "src"
add_subdirectory(src)

