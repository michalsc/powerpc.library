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

#define DFUNC(x) x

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
                DeallocatePPC(PowerPCBase, currPuddle, (APTR)mem, size + 32);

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
}
