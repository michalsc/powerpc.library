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

LONG L_AttemptSemaphorePPC(struct PrivatePPCBase* PowerPCBase, struct SignalSemaphorePPC* SemaphorePPC)
{
    DFUNC(kprintf("[PPC] powerpc.library/AttemptSemaphorePPC(%08x)\n", SemaphorePPC));

    LONG result = 0;

    LockMutexPPC(&PowerPCBase->pp_Mutex);

    struct TaskPPC* myTask = PowerPCBase->pp_ThisPPCProc;

    if ((SemaphorePPC->ssppc_SS.ss_QueueCount + 1) && (!(SemaphorePPC->ssppc_SS.ss_Owner == (struct Task*)myTask)))
    {
        result = ATTEMPT_FAILURE;
    }
    else
    {
        SemaphorePPC->ssppc_SS.ss_Owner = (struct Task*)myTask;
        SemaphorePPC->ssppc_SS.ss_QueueCount += 1;
        SemaphorePPC->ssppc_SS.ss_NestCount += 1;
        result = ATTEMPT_SUCCESS;
    }

    FreeMutexPPC(&PowerPCBase->pp_Mutex);

    return result;
}
