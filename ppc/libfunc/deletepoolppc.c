#pragma pack(push,2)
#include <exec/types.h>
#include <exec/nodes.h>
#include <exec/lists.h>
#include <exec/memory.h>
#include <powerpc/powerpc.h>
#include <powerpc/powerpc_protos.h>
#pragma pack(pop)

#include "../support.h"
#include "../../src/powerpc.h"

#define DFUNC(x) x

void L_DeletePoolPPC(struct PrivatePPCBase* PowerPCBase, APTR poolheader)
{
    DFUNC(kprintf("[PPC] powerpc.library/DeletePoolPPC(%08x)\n", poolheader));
    
    if (poolheader)
    {
        ObtainSemaphorePPC((struct SignalSemaphorePPC*)&PowerPCBase->pp_SemMemory);
        RemovePPC((struct Node*)poolheader);

        struct poolHeader* myheader = (struct poolHeader*)poolheader;

        struct List* puddleList = (struct List*)(&(myheader->ph_PuddleList));
        struct List* blockList = (struct List*)(&(myheader->ph_BlockList));
        struct Node* currNode;

        while ((currNode = RemHeadPPC(puddleList)) != NULL)
        {
            FreeVec68K(PowerPCBase, currNode);
        }
        while ((currNode = RemHeadPPC(blockList)) != NULL)
        {
            FreeVec68K(PowerPCBase, currNode);
        }

        FreeVec68K(PowerPCBase, poolheader);

        ReleaseSemaphorePPC((struct SignalSemaphorePPC*)&PowerPCBase->pp_SemMemory);
    }
}
