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
#include <exec/nodes.h>
#include <exec/lists.h>
#include <exec/memory.h>
#include <powerpc/powerpc.h>
#include <powerpc/tasksPPC.h>
#pragma pack(pop)

#include "../libfunc.h"
#include "../support.h"
#include "../../src/powerpc.h"
#include "../../src/constants.h"

/*
    FPSCR enable bits (PowerPC numbering, bit 0 = MSB): VE 24, OE 25, UE 26, ZE 27,
    XE 28. Enabling an exception first clears its sticky bit, so that it does not
    fire at once for an old event; enabling "invalid" clears all VX* bits, as the
    original's FPE_Enable. The exceptions are taken only when MSR[FE0/FE1] are set
    (SetHardware HW_FPEXCON).
*/
#define MTFSB0(bit) asm volatile("mtfsb0 %0" :: "i"(bit))
#define MTFSB1(bit) asm volatile("mtfsb1 %0" :: "i"(bit))

void L_ModifyFPExc(struct PrivatePPCBase* PowerPCBase, ULONG fpflags)
{
    DFUNC(kprintf("[PPC] powerpc.library/ModifyFPExc(%08x)\n", fpflags));

    (void)PowerPCBase;

    if (fpflags & FPF_EN_OVERFLOW)   { MTFSB0(3); MTFSB1(25); }
    if (fpflags & FPF_DIS_OVERFLOW)  { MTFSB0(25); }

    if (fpflags & FPF_EN_UNDERFLOW)  { MTFSB0(4); MTFSB1(26); }
    if (fpflags & FPF_DIS_UNDERFLOW) { MTFSB0(26); }

    if (fpflags & FPF_EN_ZERODIVIDE) { MTFSB0(5); MTFSB1(27); }
    if (fpflags & FPF_DIS_ZERODIVIDE){ MTFSB0(27); }

    if (fpflags & FPF_EN_INEXACT)    { MTFSB0(6); MTFSB1(28); }
    if (fpflags & FPF_DIS_INEXACT)   { MTFSB0(28); }

    if (fpflags & FPF_EN_INVALID)
    {
        MTFSB0(7);  MTFSB0(8);  MTFSB0(9);  MTFSB0(10); MTFSB0(11);
        MTFSB0(12); MTFSB0(21); MTFSB0(22); MTFSB0(23);
        MTFSB1(24);
    }
    if (fpflags & FPF_DIS_INVALID)   { MTFSB0(24); }
}
