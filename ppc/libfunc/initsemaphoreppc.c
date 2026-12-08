#pragma pack(push,2)
#include <exec/types.h>
#include <exec/nodes.h>
#include <exec/lists.h>
#include <exec/memory.h>
#include <powerpc/powerpc.h>
#include <powerpc/semaphoresPPC.h>
#pragma pack(pop)

#include <stddef.h>

#include "../libfunc.h"
#include "../support.h"

#define DFUNC(x) x

LONG L_InitSemaphorePPC(struct PrivatePPCBase* PowerPCBase, struct SignalSemaphorePPC* SemaphorePPC)
{
    DFUNC(kprintf("[PPC] powerpc.library/InitSemaphorePPC(%08x)\n", SemaphorePPC));

    LONG result = 0;
    APTR reserved;

    L_NewListPPC(PowerPCBase, (struct List*)&SemaphorePPC->ssppc_SS.ss_WaitQueue);
    SemaphorePPC->ssppc_SS.ss_Owner = 0;
    SemaphorePPC->ssppc_SS.ss_NestCount = 0;
    SemaphorePPC->ssppc_SS.ss_QueueCount = -1;

    if ((reserved = AllocVec68K(PowerPCBase, 32, MEMF_PUBLIC|MEMF_CLEAR))) //sizeof?
    {
        SemaphorePPC->ssppc_reserved = reserved;
        result = -1;
    }

    return result;
}
