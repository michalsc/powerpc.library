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

void L_RemSemaphorePPC(struct PrivatePPCBase* PowerPCBase, struct SignalSemaphorePPC* SemaphorePPC)
{
    DFUNC(kprintf("[PPC] powerpc.library/RemSemaphorePPC(%08x)\n", SemaphorePPC));

    if (SemaphorePPC != NULL) {
        ObtainSemaphorePPC((struct SignalSemaphorePPC*)&PowerPCBase->pp_SemSemList);
        RemovePPC((struct Node*)SemaphorePPC);
        ReleaseSemaphorePPC((struct SignalSemaphorePPC*)&PowerPCBase->pp_SemSemList);

        FreeSemaphorePPC(SemaphorePPC);
    }
}
