cmake_minimum_required(VERSION 3.22.1)
project(stagekit LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(oboe REQUIRED CONFIG)

add_library(stagekit SHARED
        native-lib.cpp
        AudioEngine.cpp
        SoundFontSf2.cpp
        SoundFontSfz.cpp)

target_link_libraries(stagekit oboe::oboe log android)
