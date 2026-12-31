# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 The batterycheck contributors
# Additional attribution term under GPL section 7(b): see NOTICE.md
# Battery Check for Linux: the matching source (src/) on SDL3.
#
#   cmake --preset linux && cmake --build --preset linux -j 4        (in this folder; port/README.md)
cmake_minimum_required(VERSION 3.24)
project(batterycheck C ASM)
if(WIN32)
    enable_language(CXX RC)                     # for a few files of SDL
endif()

# The game's structures hold pointers of four bytes.
if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR "The game is a 32-bit program. In the port folder: cmake --preset linux")
endif()
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()

# ---- the original source: a copy, with C for its few lines of assembler (tools/source.py)
find_package(Python3 REQUIRED COMPONENTS Interpreter)
set(ORIGINAL ${CMAKE_CURRENT_SOURCE_DIR}/../src)
set(COPY ${CMAKE_CURRENT_BINARY_DIR}/original)
execute_process(COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/source.py ${COPY} COMMAND_ERROR_IS_FATAL ANY)
file(GLOB GAME ${COPY}/*.c)
file(GLOB GALAXY ${COPY}/galaxy/*.c)
file(GLOB sources ${ORIGINAL}/*.[ch] ${ORIGINAL}/galaxy/*.[ch])
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${sources} ${CMAKE_CURRENT_SOURCE_DIR}/tools/source.py)
file(GLOB ZLIB ${ORIGINAL}/zlib/*.c)

# As VC5 did: integers wrap, 8-byte numbers are aligned to 8. -O0: some variables have two names, and gcc takes it that two names are two
# variables. signed char is the default on x86, and not everywhere.
add_library(original OBJECT ${GAME} ${ZLIB})
add_library(loaders OBJECT ${GALAXY})           # the half of the sound library that is C
foreach(library original loaders)
    target_compile_options(${library} PRIVATE -std=gnu89 -w -O0 -fno-builtin -fwrapv -fno-strict-aliasing -fsigned-char -fno-stack-protector
        $<IF:$<BOOL:${EMSCRIPTEN}>,-Wno-incompatible-function-pointer-types,-malign-double>)
endforeach()
target_compile_definitions(original PRIVATE WinMain=game_WinMain)
target_include_directories(original PRIVATE compat)
target_include_directories(loaders PRIVATE compat)

# ---- SDL3
if(NOT WIN32 AND NOT EMSCRIPTEN)
    include(cmake/lib32.cmake)
endif()
include(FetchContent)
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
set(SDL_X11_XTEST OFF CACHE BOOL "" FORCE)
set(SDL_INSTALL OFF CACHE BOOL "" FORCE)
FetchContent_Declare(SDL3
    URL https://github.com/libsdl-org/SDL/releases/download/release-3.4.22/SDL3-3.4.22.tar.gz
    URL_HASH SHA256=60311d7eb782ba4db8dcf29c01c25e04071973a464a31dd96016dcdbe3ec9427
    SYSTEM
)
FetchContent_MakeAvailable(SDL3)

# ---- the port
# Include the license and attribution files in every build directory.
configure_file(${CMAKE_CURRENT_SOURCE_DIR}/../LICENSE ${CMAKE_CURRENT_BINARY_DIR}/LICENSE COPYONLY)
configure_file(${CMAKE_CURRENT_SOURCE_DIR}/../NOTICE.md ${CMAKE_CURRENT_BINARY_DIR}/NOTICE.md COPYONLY)
configure_file(${CMAKE_CURRENT_SOURCE_DIR}/../LICENSES/MIT.txt ${CMAKE_CURRENT_BINARY_DIR}/LICENSES/MIT.txt COPYONLY)

add_executable(batterycheck src/main.c src/audio.c src/data.c src/draw.c src/files.c src/galaxy.c src/libc.c src/pad.c src/registry.c src/replay.c src/saves.c src/scene.c src/stubs.c src/video.c src/win32.c src/vars.S)
if(NOT EMSCRIPTEN)
    target_sources(batterycheck PRIVATE src/chooser.c)
endif()
target_compile_options(batterycheck PRIVATE $<$<COMPILE_LANGUAGE:C>:-std=gnu11 -Wall -Wextra -fno-strict-aliasing>)
target_include_directories(batterycheck PRIVATE compat src)
target_link_libraries(batterycheck PRIVATE original loaders SDL3::SDL3 m)
if(EMSCRIPTEN)
    # The game waits in the middle of its own functions, for the next frame or a key; a page can't, so ASYNCIFY makes the program leave and return.
    target_link_options(batterycheck PRIVATE -sASYNCIFY -sASYNCIFY_STACK_SIZE=65536 -sSTACK_SIZE=1048576 -sALLOW_MEMORY_GROWTH -sMODULARIZE
        -sEXPORT_NAME=BatteryCheck -sINVOKE_RUN=0 -sEXIT_RUNTIME -sENVIRONMENT=web,node -sEXPORTED_RUNTIME_METHODS=FS,IDBFS,ENV,callMain,HEAPU8 -lidbfs.js)
    # SDL draws with it where a browser has no WebGL, but doesn't say so to Emscripten, which leaves it out since version 7
    target_link_options(batterycheck PRIVATE "-sDEFAULT_LIBRARY_FUNCS_TO_INCLUDE=\$Browser")
    # everything a web server needs, in one folder
    set(SITE ${CMAKE_CURRENT_BINARY_DIR}/site)
    set(PAGE web/index.html web/index.js web/game.js web/cd.js web/page.css web/cover.jpg web/favicon-32.png)
    add_custom_target(site ALL
        COMMAND ${CMAKE_COMMAND} -E make_directory ${SITE}/LICENSES
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${PAGE} ../LICENSE ../NOTICE.md
            $<TARGET_FILE:batterycheck> $<TARGET_FILE_DIR:batterycheck>/batterycheck.wasm ${SITE}
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ../LICENSES/MIT.txt ${SITE}/LICENSES
        COMMAND ${CMAKE_COMMAND} -E copy_directory web/fonts ${SITE}/fonts
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} DEPENDS batterycheck ${PAGE})
endif()
if(WIN32)
    set_target_properties(batterycheck PROPERTIES WIN32_EXECUTABLE ON)      # no console window
    target_link_options(batterycheck PRIVATE -static)                       # nothing to install beside it
endif()
# the names of the game's functions stay inside: libraries have some of the same
set_target_properties(original loaders batterycheck PROPERTIES C_VISIBILITY_PRESET hidden)

# ---- tests that need nothing of the game
enable_testing()
add_test(NAME help COMMAND batterycheck --help)
add_test(NAME scenes COMMAND batterycheck --scene list)
add_test(NAME no_game COMMAND batterycheck --game ${CMAKE_CURRENT_SOURCE_DIR})
set_tests_properties(no_game PROPERTIES WILL_FAIL ON ENVIRONMENT PORT_QUIET=1)

# ---- src/draw.c against the original's own machine code: only for who has the game, on 32-bit x86 Linux
set(GAME_EXE ${CMAKE_CURRENT_SOURCE_DIR}/../original/game/Battery.exe CACHE FILEPATH "The original, for the test of the drawing")
if(CMAKE_SYSTEM_NAME STREQUAL Linux AND EXISTS ${GAME_EXE})
    add_executable(drawtest EXCLUDE_FROM_ALL tests/drawtest.c src/draw.c src/libc.c src/vars.S)
    target_compile_options(drawtest PRIVATE $<$<COMPILE_LANGUAGE:C>:-std=gnu11 -Wall -Wextra -Wno-builtin-declaration-mismatch
        -fno-strict-aliasing -fno-pie>)
    # out of the way of 0x400000, where the original goes
    target_link_options(drawtest PRIVATE -no-pie -Wl,-Ttext-segment=0x10000000)
    add_test(NAME drawtest_build COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR} --target drawtest)
    foreach(part library sprites tiles layers)
        add_test(NAME draw_${part} COMMAND drawtest ${GAME_EXE} ${part})
        set_tests_properties(draw_${part} PROPERTIES FIXTURES_REQUIRED drawtest)
    endforeach()
    set_tests_properties(drawtest_build PROPERTIES FIXTURES_SETUP drawtest)

    # the same for src/galaxy.c, with the music of each level
    add_executable(soundtest EXCLUDE_FROM_ALL tests/soundtest.c src/galaxy.c src/vars.S $<TARGET_OBJECTS:loaders>)
    target_compile_options(soundtest PRIVATE $<$<COMPILE_LANGUAGE:C>:-std=gnu11 -Wall -Wextra -fno-strict-aliasing -fno-pie>)
    target_include_directories(soundtest PRIVATE src)
    target_link_options(soundtest PRIVATE -no-pie -Wl,-Ttext-segment=0x10000000)
    add_test(NAME soundtest_build COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR} --target soundtest)
    set_tests_properties(soundtest_build PROPERTIES FIXTURES_SETUP soundtest DEPENDS drawtest_build)
    get_filename_component(GAME_FOLDER ${GAME_EXE} DIRECTORY)
    foreach(music Binnen Boss Rain)
        add_test(NAME sound_${music} COMMAND soundtest ${GAME_EXE} ${GAME_FOLDER}/${music}.xm)
        set_tests_properties(sound_${music} PROPERTIES FIXTURES_REQUIRED soundtest)
    endforeach()
endif()
