# Copyright © 2026 Michal Schulz <michal.schulz@gmx.de>
# https://github.com/michalsc
#
# This Source Code Form is subject to the terms of the
# Mozilla Public License, v. 2.0. If a copy of the MPL was not distributed
# with this file, You can obtain one at http://mozilla.org/MPL/2.0/.

cmake_minimum_required(VERSION 3.14.0)
project(Emu68-PowerPC-ROM VERSION 1.0.0)
set(PROJECT_VERSION 1.0.0)

find_program(GZIP gzip REQUIRED)
find_program(XXD xxd REQUIRED)

include(../cmake/verstring.cmake)

set(CMAKE_C_EXTENSIONS ON)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_C_STANDARD 23)

add_executable(ppc_rom
  init.c
  kernel.c
  support.c
  patcher.c
  msgframe.c
  mutex.c
  scheduler.c
  mmu.c

  libfunc/run68k.c
  libfunc/waitfor68k.c
  libfunc/allocvecppc.c
  libfunc/freevecppc.c
  libfunc/getsystimeppc.c
  libfunc/snooptask.c
  libfunc/endsnooptask.c
  libfunc/freeallmem.c
  libfunc/allocpooledppc.c
  libfunc/freepooledppc.c
  libfunc/createpoolppc.c
  libfunc/deletepoolppc.c
  libfunc/allocsignalppc.c
  libfunc/freesignalppc.c
  libfunc/setsignalppc.c
  libfunc/signalppc.c
  libfunc/signal68k.c
  libfunc/run68klowlevel.c
  libfunc/addheadppc.c
  libfunc/addtailppc.c
  libfunc/addtimeppc.c
  libfunc/changemmu.c
  libfunc/cmptimeppc.c
  libfunc/copymemppc.c
  libfunc/enqueueppc.c
  libfunc/findnameppc.c
  libfunc/findtagitemppc.c
  libfunc/gettagdatappc.c
  libfunc/newlistppc.c
  libfunc/nexttagitemppc.c
  libfunc/subtimeppc.c
  libfunc/removeppc.c
  libfunc/remheadppc.c
  libfunc/remtailppc.c
  libfunc/sprintf.c
  libfunc/insertppc.c
  libfunc/getinfo.c
  libfunc/gethalinfo.c
  libfunc/super.c
  libfunc/user.c
  libfunc/causeinterrupt.c
  libfunc/starttask.c
  libfunc/waitppc.c
  libfunc/initsemaphoreppc.c
  libfunc/obtainsemaphoreppc.c
  libfunc/findsemaphoreppc.c
  libfunc/releasesemaphoreppc.c
  libfunc/freesemaphoreppc.c
  libfunc/attemptsemaphoreppc.c
  libfunc/addsemaphoreppc.c
  libfunc/remsemaphoreppc.c
  libfunc/trysemaphoreppc.c
  libfunc/getmsgppc.c
  libfunc/putmsgppc.c
  libfunc/replymsgppc.c
  libfunc/isexceptionmode.c
  libfunc/waittime.c
  libfunc/createmsgportppc.c
  libfunc/deletemsgportppc.c
  libfunc/locktasklist.c
  libfunc/unlocktasklist.c
  libfunc/addportppc.c
  libfunc/putpublicmsgppc.c
  libfunc/adduniqueportppc.c
  libfunc/adduniquesemaphoreppc.c
  libfunc/sethardware.c
  libfunc/setexceptppc.c
  libfunc/modifyfpexc.c
  libfunc/changestack.c
  libfunc/systemstart.c
  libfunc/remportppc.c
  libfunc/findportppc.c
  libfunc/waitportppc.c
  libfunc/createtaskppc.c
  libfunc/endtask.c
  libfunc/deletetaskppc.c
  libfunc/findtaskppc.c
  libfunc/procureppc.c
  libfunc/vacateppc.c
  libfunc/setnicevalue.c
  libfunc/settaskprippc.c
  libfunc/allocprivatemem.c
  libfunc/freeprivatemem.c
  libfunc/allocxmsgppc.c
  libfunc/freexmsgppc.c
  libfunc/putxmsgppc.c
  libfunc/setcache.c
  libfunc/rawdofmtppc.c
  libfunc/setexchandler.c
  libfunc/remexchandler.c
  libfunc/setscheduling.c
  libfunc/obtainsemaphoresharedppc.c
  libfunc/attemptsemaphoresharedppc.c
  libfunc/findtaskbyid.c
  libfunc/setreplyportppc.c
)

get_verstring(VERSTRING)
get_git_hash(GIT_HASH)

target_link_options(ppc_rom PRIVATE -Wl,--build-id=none -nostdlib -nostartfiles -static -Wl,-Map -Wl,${CMAKE_BINARY_DIR}/ppc_rom.map -T ${LINKER_SCRIPT} ${CMAKE_CURRENT_SOURCE_DIR}/ldscript-ppc.lds)
# WarpOS uses the PowerOpen ABI: r2 is the caller's TOC and must survive every
# library call, r12 is volatile. -fcall-saved-r2 did not do that -- GCC's PPC32
# prologue saves only r13-r31, so r2 was allocated without being saved. With
# -ffixed-r2 GCC never touches r2; the call helpers set it in asm. r13 (the small
# data base under SysV/PowerUP) is saved by the prologue, so -fcall-saved-r13 works.
target_compile_options(ppc_rom PRIVATE -fno-pic -fno-delete-null-pointer-checks -fpack-struct=2 -falign-functions=32 -O2 -mcpu=G3 -fno-asynchronous-unwind-tables -fno-dwarf2-cfi-asm -fno-strict-aliasing -fno-exceptions -ffreestanding -ffixed-r2 -fcall-saved-r13 -Wall -Wextra -Werror)
target_include_directories(ppc_rom PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include ${CMAKE_BINARY_DIR})
target_compile_definitions(ppc_rom PRIVATE __PPC__ __timeval_defined)

target_include_directories(ppc_rom PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../include)
target_include_directories(ppc_rom PRIVATE /opt/m68k-amigaos/m68k-amigaos/ndk-include)

add_custom_command(
    TARGET ppc_rom POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -v -O binary ppc_rom ppc_rom.img
    COMMAND ${XXD} -i ppc_rom.img >ppc_rom.h
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
)

configure_file(version.h.in version.h @ONLY)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/.git/index)
