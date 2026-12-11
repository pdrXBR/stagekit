cmake_minimum_required(VERSION 3.22.1)
project(stagekit LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(oboe REQUIRED CONFIG)

# O Android NDK não suporta o linker 'gold'; força 'lld' (suportado no NDK).
set(CMAKE_CXX_LINKER "lld" CACHE STRING "" FORCE)
set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -fuse-ld=lld")
set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} -fuse-ld=lld")
set(CMAKE_STATIC_LINKER_FLAGS "${CMAKE_STATIC_LINKER_FLAGS} -fuse-ld=lld")

# Desabilita IPO/LTO do sfizz (testes internos usam linker gold, indisponível no NDK).
set(ENABLE_LTO OFF CACHE BOOL "" FORCE)

# --- Integração do sfizz (lib SFZ) ---
# Vendoring: fontes do sfizz e dependências CPM ficam em third_party/,
# sem depender de internet no runner do CI.
set(CPM_SOURCE_CACHE "${CMAKE_CURRENT_SOURCE_DIR}/third_party/cpm-source-cache" CACHE PATH "CPM source cache")

include(FetchContent)
FetchContent_Declare(
    sfizz
    SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/sfizz"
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
