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

void L_FreePooledPPC(struct PrivatePPCBase* PowerPCBase, APTR poolheader, APTR ptr, ULONG size)
{
    DFUNC(kprintf("[PPC] powerpc.library/FreePooledPPC(%08x, %08x, %08x, %08x)\n", poolheader, ptr, size, 0));
    
    struct poolHeader* myHeader = poolheader;

    if ((!(ptr)) || (!(myHeader)))
    {
        return;
    }
    if (!(size))
    {
        size = (*((ULONG*)((ULONG)ptr - 4))) - 32;
    }

    ULONG mem = (ULONG)ptr - 32;
    ULONG error = 0;

    L_ObtainSemaphorePPC(PowerPCBase, (struct SignalSemaphorePPC*)&PowerPCBase->pp_SemMemory);

    if ((myHeader->ph_ThresholdSize < size) || ((size + 32) > myHeader->ph_PuddleSize))     //F4: myAllocPooledPPC's test, so a block is freed the way it was made
    {
        L_RemovePPC(PowerPCBase, (struct Node*)mem);
        FreeVec68K(PowerPCBase, (APTR)mem);
    }
    else
    {
        struct MemHeader* currPuddle = (struct MemHeader*)myHeader->ph_PuddleList.mlh_Head;
        struct MemHeader* nextPuddle;

        while ((nextPuddle = (struct MemHeader*)currPuddle->mh_Node.ln_Succ) != NULL)
        {
            if ((mem >= (ULONG)currPuddle->mh_Lower) && (mem < (ULONG)currPuddle->mh_Upper))
            {
                if ((error = DeallocatePPC(PowerPCBase, currPuddle, (APTR)mem, size + 32)) != 0)
                {
                    break;
                }

                L_RemovePPC(PowerPCBase, (struct Node*)currPuddle);

                if (currPuddle->mh_Free == myHeader->ph_PuddleSize)
                {
                    FreeVec68K(PowerPCBase, currPuddle);
                }
                else
                {
                    ULONG divider = (myHeader->ph_PuddleSize >> 8) & 0xffffff;
                    ULONG granularity = (currPuddle->mh_Free / divider) + 0x80;
                    currPuddle->mh_Node.ln_Pri = (UBYTE)granularity;
                    L_EnqueuePPC(PowerPCBase, (struct List*)&myHeader->ph_PuddleList, (struct Node*)currPuddle);
                }
                break;
            }
            currPuddle = nextPuddle;
        }
    }

    L_ReleaseSemaphorePPC(PowerPCBase, (struct SignalSemaphorePPC*)&PowerPCBase->pp_SemMemory);

    /* Freed twice: the task is stopped as before, but no longer as the semaphore's owner */
    if (error)
    {
        HaltError(error);
    }
}
