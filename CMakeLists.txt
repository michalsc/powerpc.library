# Copyright © 2025-2026 Michal Schulz <michal.schulz@gmx.de>
# https://github.com/michalsc
#
# This Source Code Form is subject to the terms of the
# Mozilla Public License, v. 2.0. If a copy of the MPL was not distributed
# with this file, You can obtain one at http://mozilla.org/MPL/2.0/.

cmake_minimum_required(VERSION 3.14.0)
project(powerpc VERSION 17.15)

include(cmake/bin2h.cmake)
include(cmake/verstring.cmake)
get_verstring(VERSTRING)
get_git_hash(GIT_HASH)

if(NOT TARGET devicetree)
    add_subdirectory(devicetree.resource EXCLUDE_FROM_ALL)
endif()

add_library(powerpc INTERFACE)
target_include_directories(powerpc INTERFACE include)

add_custom_target(build_ppc
    COMMAND ${CMAKE_COMMAND}
        -S ${CMAKE_CURRENT_SOURCE_DIR}/ppc
        -B ${CMAKE_CURRENT_BINARY_DIR}/ppc
        -DCMAKE_TOOLCHAIN_FILE=${CMAKE_CURRENT_SOURCE_DIR}/toolchains/ppc-linux-gnu.cmake
    COMMAND ${CMAKE_COMMAND}
        --build ${CMAKE_CURRENT_BINARY_DIR}/ppc
    COMMAND ${CMAKE_COMMAND}
        -E copy ${CMAKE_CURRENT_BINARY_DIR}/ppc/ppc_rom.h ${CMAKE_CURRENT_BINARY_DIR}/ppc_rom.h
    USES_TERMINAL
)

add_executable(powerpc.library
    src/main.c
    src/init.c
    src/support.c
    src/process.c
    src/interrupt.c
    src/msgframe.c
    src/asmstubs.c

    src/libfunc/runppc.c
    src/libfunc/waitforppc.c
    src/libfunc/getcpu.c
    src/libfunc/powerdebugmode.c
    src/libfunc/allocvec32.c
    src/libfunc/freevec32.c
    src/libfunc/sprintf68k.c
    src/libfunc/allocxmsg.c
    src/libfunc/freexmsg.c
    src/libfunc/putxmsg.c
    src/libfunc/getppcstate.c
    src/libfunc/createppctask.c
    src/libfunc/setcache68k.c
    src/libfunc/causeppcinterrupt.c
)

# The companion ROM is built by default only in standalone builds. The 68k
# library does not use any of its build outputs.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    add_dependencies(powerpc.library build_ppc)
    install(FILES ${CMAKE_CURRENT_BINARY_DIR}/ppc_rom.h DESTINATION .)
endif()

bin_to_header(powerpc.library)

target_link_options(powerpc.library PRIVATE -m68040 -ffreestanding -nostdlib -nostartfiles  -Wl,-e_rom_start -Wl,-T${CMAKE_CURRENT_SOURCE_DIR}/ldscript.lds)
target_compile_options(powerpc.library PRIVATE -Os -m68040 -fomit-frame-pointer)
target_compile_definitions(powerpc.library PRIVATE 
    VERSION_STRING="${VERSTRING}"
    GIT_HASH=0x${GIT_HASH}
)
target_include_directories(powerpc.library PRIVATE include)
target_link_libraries(powerpc.library devicetree amiga)

set_target_properties(powerpc.library PROPERTIES LINK_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/ldscript.lds)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/.git/index)

install(FILES ${CMAKE_CURRENT_BINARY_DIR}/powerpc.library.h DESTINATION .)
