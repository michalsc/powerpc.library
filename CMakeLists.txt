# Copyright © 2025-2026 Michal Schulz <michal.schulz@gmx.de>
# https://github.com/michalsc
#
# This Source Code Form is subject to the terms of the
# Mozilla Public License, v. 2.0. If a copy of the MPL was not distributed
# with this file, You can obtain one at http://mozilla.org/MPL/2.0/.

cmake_minimum_required(VERSION 3.14.0)
project(powerpc VERSION 20.1)

include(cmake/bin2h.cmake)
include(cmake/verstring.cmake)
get_verstring(VERSTRING)
get_git_hash(GIT_HASH)

if(NOT TARGET devicetree)
    add_subdirectory(devicetree.resource EXCLUDE_FROM_ALL)
endif()

add_library(powerpc INTERFACE)
target_include_directories(powerpc INTERFACE include)

# The PPC ROM is configured and built in its own CMake run. The m68k environment of the
# build container (CMAKE_TOOLCHAIN_FILE, CC, CXX, ... from the environment) must not
# reach it: the try_compile projects of that run would otherwise pick up the m68k
# toolchain from the environment and fail ("CMAKE_C_COMPILER not set").
set(PPC_CLEAN_ENV ${CMAKE_COMMAND} -E env
    --unset=CMAKE_TOOLCHAIN_FILE --unset=CMAKE_PREFIX_PATH
    --unset=CC --unset=CXX --unset=AR --unset=AS --unset=LD --unset=RANLIB)

add_custom_target(build_ppc
    COMMAND ${PPC_CLEAN_ENV} ${CMAKE_COMMAND}
        -S ${CMAKE_SOURCE_DIR}/ppc
        -B ${CMAKE_BINARY_DIR}/ppc
        -DCMAKE_TOOLCHAIN_FILE=${CMAKE_CURRENT_SOURCE_DIR}/toolchains/ppc-linux-gnu.cmake
    COMMAND ${PPC_CLEAN_ENV} ${CMAKE_COMMAND}
        --build ${CMAKE_BINARY_DIR}/ppc
    COMMAND ${CMAKE_COMMAND}
        -E copy ${CMAKE_BINARY_DIR}/ppc/ppc_rom.h ${CMAKE_BINARY_DIR}/ppc_rom.h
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
    src/warp.c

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

add_dependencies(powerpc.library build_ppc)

target_link_options(powerpc.library PRIVATE -m68040 -ffreestanding -nostdlib -nostartfiles  -Wl,-e_rom_start -Wl,-T${CMAKE_CURRENT_SOURCE_DIR}/ldscript.lds)
target_compile_options(powerpc.library PRIVATE -Os -m68040 -fomit-frame-pointer)
target_compile_definitions(powerpc.library PRIVATE 
    VERSION_STRING="${VERSTRING}"
    GIT_HASH=0x${GIT_HASH}
    PPC_VERSION=${PROJECT_VERSION_MAJOR}
    PPC_REVISION=${PROJECT_VERSION_MINOR}
)
target_include_directories(powerpc.library PRIVATE include)
target_link_libraries(powerpc.library devicetree amiga)

set_target_properties(powerpc.library PROPERTIES LINK_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/ldscript.lds)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/.git/index)

install(FILES ${CMAKE_BINARY_DIR}/ppc_rom.h DESTINATION src/boards/)
install(FILES ${CMAKE_BINARY_DIR}/powerpc.library DESTINATION modules/)
