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
#include <powerpc/powerpc.h>
#pragma pack(pop)

#include "../libfunc.h"
#include "../support.h"
#include "../../src/powerpc.h"
#include "../../src/constants.h"

#undef DFUNC
#define DFUNC(x) x

void L_SetCache(struct PrivatePPCBase* PowerPCBase, ULONG flags, APTR start, ULONG length)
{
    DFUNC(kprintf("[PPC] powerpc.library/SetCache(%x, %08x, %08x)\n", flags, start, length));

    (void)PowerPCBase;
    (void)start;
    (void)length;

    /*
        SetCache on Emu68

        Data side: the PPC sees Pi RAM shared coherently with the m68k core, the
        VC4 framebuffer (write-through), unicam/CMA memory (non-cacheable) and the
        Amiga bus (device). No observer needs a clean or an invalidate, so
        DCACHEFLUSH and DCACHEINV only order the accesses. dcbi is not used: the
        host cache line is 64 bytes, not 32 as on the PowerPC, so a per-line
        invalidate would reach data outside the requested range.

        Instruction side: every icbi makes Emu68 drop all translated code, so one
        icbi covers any range; isync ends the current translated block.

        The caches cannot be switched off or locked: OFF/ON/LOCK/UNLOCK and the L2
        functions are accepted and do nothing, and GetInfo keeps reporting
        CACHEF_ON_UNLOCKED, which stays true.

        All of this works in user mode, so the call does not enter the kernel.
    */
    switch (flags)
    {
        case CACHE_ICACHEINV:
        {
            __asm__ volatile(
                "sync           \n"
                "icbi   0, %0   \n"   /* address ignored by Emu68, any mapped one will do */
                "sync           \n"
                "isync          \n"
                :: "r"(L_SetCache) : "memory");
            break;
        }
        case CACHE_DCACHEFLUSH:
        case CACHE_DCACHEINV:
        {
            sync();
            break;
        }
        default:
            break;
    }
}
