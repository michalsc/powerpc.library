/*
    Copyright © 2026 Michal Schulz <michal.schulz@gmx.de>
    https://github.com/michalsc

    This Source Code Form is subject to the terms of the
    Mozilla Public License, v. 2.0. If a copy of the MPL was not distributed
    with this file, You can obtain one at http://mozilla.org/MPL/2.0/.
*/

MEMORY
{
    ROM (rx) : ORIGIN = 0xfff00000, LENGTH = 128K
    INV (rwx) : ORIGIN = 0xdeadbeef, LENGTH = 0
}

SECTIONS
{
    .text :
    {
        *(.vectors)
        *(.startup)
        *(.text)
        __noswitch_start = .;
        *(.text.noswitch)
        __noswitch_end = .;
        *(.text.*)
        *(.stub)
    } > ROM = 0

    .rodata :
    {
        *(.rodata)
        *(.rodata.*)
        *(.gnu.linkonce.r.*)
    } > ROM

    .rodata1 : { *(.rodata1) } > ROM

    .sdata2 : { *(.sdata2) *(.sdata2.*) *(.gnu.linkonce.s2.*) } > ROM

    .trailer :
    {
        . = ALIGN(0x1000) - 4;
        LONG(-1)
    } > ROM = -1

    .bss : { *(.bss) } > INV
    .data : { *(.data) } > INV
}
