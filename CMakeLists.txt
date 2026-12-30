cmake_minimum_required(VERSION 3.13)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
# The GameTiger SDK: the board, the engine, the list of games and the slot for programs
if(NOT EXISTS ${CMAKE_CURRENT_LIST_DIR}/sdk/gametiger.cmake)
    message(FATAL_ERROR "The submodule sdk is missing. Run: git submodule update --init sdk")
endif()
include(${CMAKE_CURRENT_LIST_DIR}/sdk/gametiger.cmake)
include($ENV{PICO_SDK_PATH}/external/pico_sdk_import.cmake)
project(gametiger_nes LANGUAGES C CXX ASM)
pico_sdk_init()

set(SOURCES src/registry.cpp src/icons.cpp src/screens/nesgames.cpp src/screens/nesscreen.cpp
    src/nes/apu.cpp src/nes/cartridge.cpp src/nes/cpu.cpp src/nes/nes.cpp src/nes/ppu.cpp)
add_executable(gametiger_nes ${SOURCES})
set_source_files_properties(${SOURCES} PROPERTIES COMPILE_OPTIONS "-Wall;-Wextra;-Wno-unused-parameter")
# The faster code of -O3 is larger, and has to fit into the RAM
set_source_files_properties(src/nes/apu.cpp src/nes/cpu.cpp src/nes/nes.cpp src/nes/ppu.cpp PROPERTIES
    COMPILE_OPTIONS "-Wall;-Wextra;-Wno-unused-parameter;-O2")
target_include_directories(gametiger_nes PRIVATE src assets)
gametiger_app(gametiger_nes)
