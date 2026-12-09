// Copyright (c) 2019-2021, 2024, 2026 Dennis van der Boon
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.

#pragma pack(push,2)
#include <exec/types.h>
#include <devices/timer.h>
#include <powerpc/powerpc.h>
#pragma pack(pop)

#include "../support.h"
#include "../../src/powerpc.h"
#include "../../src/constants.h"

#define DFUNC(x) x

/*
    SuperTrap: in user mode the mfpvr at SuperLocation raises a program
    exception. The kernel recognises it by this address alone, skips the
    instruction, clears MSR[PR] and sets the frame's r0 to 0, so 0 is
    returned. In supervisor mode mfpvr executes and -1 is returned.
    Only r0 and r3 are changed.
*/
__asm__(
"       .pushsection .text              \n"
"       .balign 4                       \n"
"       .globl  SuperTrap               \n"
"       .type   SuperTrap, @function    \n"
"SuperTrap:                             \n"
"       li      0, -1                   \n"
"       .globl  SuperLocation           \n"
"SuperLocation:                         \n"
"       mfpvr   3                       \n"
"       mr      3, 0                    \n"
"       blr                             \n"
"       .size   SuperTrap, . - SuperTrap\n"
"       .popsection                     \n"
);

ULONG SuperTrap(void);

/*
    Returns 0 when this call switched to supervisor mode, -1 when the caller
    was in supervisor mode already. Pass the result to User().
*/
ULONG L_Super(struct PrivatePPCBase *)
{
    DFUNC(kprintf("[PPC] powerpc.library/Super()\n"));

    return SuperTrap();
}
