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
