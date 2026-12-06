#pragma pack(push,2)
#include <exec/types.h>
#include <exec/nodes.h>
#include <exec/lists.h>
#include <powerpc/powerpc.h>
#include <powerpc/powerpc_protos.h>
#pragma pack(pop)

#include "../support.h"
#include "../../src/powerpc.h"

#define DFUNC(x) x

APTR L_CreatePoolPPC(struct PrivatePPCBase* PowerPCBase, ULONG flags, ULONG puddle_size, ULONG thres_size)
{
    DFUNC(kprintf("[PPC] powerpc.library/CreatePoolPPC(%08x, %08x, %08x)\n", puddle_size, thres_size, flags));
    
    struct poolHeader* myPoolHeader = 0;

    if (puddle_size >= thres_size)
    {
        if ((myPoolHeader = AllocVec68K(PowerPCBase, sizeof(struct poolHeader), flags)) != NULL)
        {
            puddle_size = (puddle_size + 31) & -32;
            NewListPPC((struct List*)&myPoolHeader->ph_PuddleList);
            NewListPPC((struct List*)&myPoolHeader->ph_BlockList);

            myPoolHeader->ph_Requirements = flags;
            myPoolHeader->ph_PuddleSize = puddle_size;
            myPoolHeader->ph_ThresholdSize = thres_size;

            AddHeadPPC(&PowerPCBase->pp_ThisPPCProc->tp_TaskPools, (struct Node*)&myPoolHeader->ph_Node);
        }
    }

    return myPoolHeader;
}
