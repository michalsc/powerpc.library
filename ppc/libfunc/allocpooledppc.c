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

APTR L_AllocPooledPPC(struct PrivatePPCBase* PowerPCBase, APTR poolheader, ULONG size)
{
    DFUNC(kprintf("[PPC] powerpc.library/AllocPooledPPC(%08x, %08x)\n", poolheader, size));
    
    struct Node* memBlock;
    struct MemHeader* puddle;
    APTR mem = NULL;
    struct poolHeader* myHeader = (struct poolHeader*)poolheader;

    if ((!(myHeader)) || (!(size)))
    {
        return NULL;
    }

    L_ObtainSemaphorePPC(PowerPCBase, (struct SignalSemaphorePPC*)&PowerPCBase->pp_SemMemory);

    /*
     * F4: A REQUEST THAT CAN NEVER FIT IN A PUDDLE GETS ITS OWN BLOCK, as one
     * above the threshold does. A puddle chunk is size + 32 (the header),
     * so sizes in (PuddleSize - 32, ThresholdSize] failed in every puddle,
     * returned NULL, and left an empty puddle behind on each call (two on
     * the first). The user's option B, beyond WarpOS, which rounds puddles
     * up to 4K (pool.c:47) and frees a puddle it cannot use (pool.c:170)
     * but still refuses what does not fit. With this test a fresh puddle
     * always fits, so none is left empty. myFreePooledPPC below decides
     * with the same test.
     */
    if ((myHeader->ph_ThresholdSize < size) || ((size + 32) > myHeader->ph_PuddleSize))
    {
        if ((memBlock = AllocVec68K(PowerPCBase, size+32, myHeader->ph_Requirements)) != NULL)
        {
            memBlock->ln_Type = NT_MEMORY;
            L_AddHeadPPC(PowerPCBase, (struct List*)&myHeader->ph_BlockList, memBlock);
            mem = (APTR)((ULONG)memBlock + 32);
            (*((ULONG*)((ULONG)mem - 4))) = size + 32;
        }
    }
    else
    {
        if (!(puddle = (struct MemHeader*)L_RemHeadPPC(PowerPCBase, (struct List*)&myHeader->ph_PuddleList)))
        {
            if ((puddle = AllocVec68K(PowerPCBase, myHeader->ph_PuddleSize + sizeof(struct MemHeader), myHeader->ph_Requirements)) != NULL)
            {
                struct MemChunk* startPuddle = (struct MemChunk*)((ULONG)puddle + sizeof(struct MemHeader));
                puddle->mh_First = startPuddle;
                puddle->mh_Lower = startPuddle;
                puddle->mh_Node.ln_Type = NT_MEMORY;
                puddle->mh_Attributes = myHeader->ph_Requirements;
                startPuddle->mc_Next = NULL;
                startPuddle->mc_Bytes = myHeader->ph_PuddleSize;
                puddle->mh_Free = myHeader->ph_PuddleSize;
                puddle->mh_Upper = (APTR)((ULONG)startPuddle + myHeader->ph_PuddleSize);
            }
        }
        if (puddle)
        {
            if (!(mem = AllocatePPC(PowerPCBase, puddle, size + 32)))
            {
                L_AddHeadPPC(PowerPCBase, (struct List*)&myHeader->ph_PuddleList, (struct Node*)puddle);

                if ((puddle = AllocVec68K(PowerPCBase, myHeader->ph_PuddleSize + sizeof(struct MemHeader), myHeader->ph_Requirements)) != NULL)
                {
                    struct MemChunk* startPuddle = (struct MemChunk*)((ULONG)puddle + sizeof(struct MemHeader));
                    puddle->mh_First = startPuddle;
                    puddle->mh_Lower = startPuddle;
                    puddle->mh_Node.ln_Type = NT_MEMORY;
                    puddle->mh_Attributes = myHeader->ph_Requirements;
                    startPuddle->mc_Next = NULL;
                    startPuddle->mc_Bytes = myHeader->ph_PuddleSize;
                    puddle->mh_Free = myHeader->ph_PuddleSize;
                    puddle->mh_Upper = (APTR)((ULONG)startPuddle + myHeader->ph_PuddleSize);
                    mem = AllocatePPC(PowerPCBase, puddle, size + 32);
                 }
            }
            if (puddle)
            {
                ULONG divider = (myHeader->ph_PuddleSize >> 8) & 0xffffff;
                ULONG granularity = (puddle->mh_Free / divider) + 0x80;
                puddle->mh_Node.ln_Pri = (UBYTE)granularity;
                L_EnqueuePPC(PowerPCBase, (struct List*)&myHeader->ph_PuddleList, (struct Node*)puddle);
            }
            if (mem)
            {
                mem = (APTR)((ULONG)mem + 32);
                (*((ULONG*)((ULONG)mem - 4))) = size + 32;
            }
        }
    }

    L_ReleaseSemaphorePPC(PowerPCBase, (struct SignalSemaphorePPC*)&PowerPCBase->pp_SemMemory);

    return mem;
}
