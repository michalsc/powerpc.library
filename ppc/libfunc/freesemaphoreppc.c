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

void L_FreeSemaphorePPC(struct PrivatePPCBase* PowerPCBase, struct SignalSemaphorePPC* SemaphorePPC)
{
    DFUNC(kprintf("[PPC] powerpc.library/FreeSemaphorePPC(%08x)\n", SemaphorePPC));

    if (SemaphorePPC)
    {
        if (SemaphorePPC->ssppc_reserved)
        {
            FreeVec68K(PowerPCBase, SemaphorePPC->ssppc_reserved);
            SemaphorePPC->ssppc_reserved = NULL;
        }
    }

    return;
}