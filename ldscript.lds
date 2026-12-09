/*
    Copyright © 2025-2026 Michal Schulz <michal.schulz@gmx.de>
    https://github.com/michalsc

    This Source Code Form is subject to the terms of the
    Mozilla Public License, v. 2.0. If a copy of the MPL was not distributed
    with this file, You can obtain one at http://mozilla.org/MPL/2.0/.
*/

MEMORY
{
    rom (rx) : org = 0x00000000, l = 64K
    ram (rw) : org = 0xdeaddead, l = 0M
}

ENTRY(_rom_start)

SECTIONS
{
    .text :
    {
        _rom_start = .;

        /* Everything from main.c will be copied to ram together with DiagArea */
        *main.c.o(.text .text.* .rodata .rodata.*)

        *(.text .text.* .rodata .rodata.*)
        *(.eh_frame)

        /*. = ALIGN(4096);*/
    } >rom = 0xff

    _rom_end = .;

    .data : {
        *(.data .data.*)
    } >ram

    .bss : {
        *(.bss)
    } >ram
}
