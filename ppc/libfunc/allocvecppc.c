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
#pragma pack(pop)

#include "../libfunc.h"
#include "../support.h"
#include "../../src/powerpc.h"
#include "../../src/constants.h"

#define DFUNC(x) x

APTR L_AllocVecPPC(struct PrivatePPCBase* PowerPCBase, ULONG size, ULONG flags, ULONG align)
{
    DFUNC(kprintf("[PPC] powerpc.library/AllocVecPPC(%08x, %08x, %08x)\n", size, flags, align));
    
    APTR mem = 0;

    flags = (flags & ~MEMF_CHIP);

    struct poolHeader* currPool = (struct poolHeader*)PowerPCBase->pp_ThisPPCProc->tp_TaskPools.lh_Head;
    struct poolHeader* nextPool;

    while ((nextPool = (struct poolHeader*)currPool->ph_Node.mln_Succ) != NULL)
    {
        if ((currPool->ph_ThresholdSize == 0x40020) && (currPool->ph_Requirements == flags))
        {
            break;
        }
        currPool = nextPool;
    }

    if (!(align) || (align & 0x1f))
    {
        align = 32;
    }
    else
    {
        ULONG zeros = getLeadZ(align - 1);
        zeros = 32 - zeros;
        align = 1 << zeros;
    }
    if (!(nextPool))
    {
        currPool = L_CreatePoolPPC(PowerPCBase, flags, 0x80200, 0x40020);
    }
    if (currPool)
    {
        mem = L_AllocPooledPPC(PowerPCBase, currPool, size + align + 32);
    }
    if (mem)
    {
        ULONG origmem = (ULONG)mem;
        mem = (APTR)(((ULONG)mem + 31 + align) & (-align));
        ULONG* values = mem;
        values[-1] = size + align + 32;
        values[-2] = (ULONG)currPool;
        values[-3] = origmem;
        values[-4] = MAGIC_COOKIE;
    }

    return mem;
}
