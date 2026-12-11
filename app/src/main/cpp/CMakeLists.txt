cmake_minimum_required(VERSION 3.22.1)
project(stagekit LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(oboe REQUIRED CONFIG)

# --- Integração do sfizz (lib SFZ) ---
# Baixa e compila o sfizz automaticamente durante o configure do CMake.
include(FetchContent)
FetchContent_Declare(
    sfizz
    GIT_REPOSITORY https://github.com/sfztools/sfizz.git
    GIT_TAG        main
)
# Desabilita features pesadas/desnecessárias para o StageKit.
set(SFIZZ_SHARED OFF CACHE STRING "" FORCE)
set(SFIZZ_STATIC ON CACHE STRING "" FORCE)
set(SFIZZ_INSTALL OFF CACHE STRING "" FORCE)
set(SFIZZ_OPENMP_SIMD OFF CACHE STRING "" FORCE)
set(SFIZZ_USE_SNDFILE OFF CACHE STRING "" FORCE)
set(SFIZZ_DOWNLOAD_DEPENDENCIES_ONLY OFF CACHE STRING "" FORCE)
FetchContent_MakeAvailable(sfizz)

add_library(stagekit SHARED
        native-lib.cpp
        AudioEngine.cpp
        SoundFontSf2.cpp
        SoundFontSfzz.cpp)

target_link_libraries(stagekit oboe::oboe log android sfizz::sfizz)

target_include_directories(stagekit PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR})
