#pragma pack(push,2)
#include <exec/types.h>
#include <exec/nodes.h>
#include <exec/lists.h>
#include <exec/memory.h>
#include <powerpc/powerpc.h>
#include <powerpc/semaphoresPPC.h>
#include <powerpc/powerpc_protos.h>
#pragma pack(pop)

#include <stddef.h>

#include "../support.h"

#define DFUNC(x) x

LONG L_AddSemaphorePPC(struct PrivatePPCBase* PowerPCBase, struct SignalSemaphorePPC* SemaphorePPC)
{
    DFUNC(kprintf("[PPC] powerpc.library/AddSemaphorePPC(%08x)\n", SemaphorePPC));

    LONG result = 0;

    if ((result = InitSemaphorePPC(SemaphorePPC)))
    {
        ObtainSemaphorePPC((struct SignalSemaphorePPC*)&PowerPCBase->pp_SemSemList);

        EnqueuePPC((struct List*)&PowerPCBase->pp_Semaphores, (struct Node*)SemaphorePPC);

        ReleaseSemaphorePPC((struct SignalSemaphorePPC*)&PowerPCBase->pp_SemSemList);

    }

    return result;
}
