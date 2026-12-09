#pragma pack(push,2)
#include <exec/types.h>
#include <exec/nodes.h>
#include <exec/lists.h>
#include <powerpc/powerpc.h>
#include <powerpc/semaphoresPPC.h>
#pragma pack(pop)

#include <stddef.h>

#include "../libfunc.h"
#include "../support.h"

#define DFUNC(x) x

LONG L_AttemptSemaphoreSharedPPC(struct PrivatePPCBase* PowerPCBase, struct SignalSemaphorePPC* SemaphorePPC)
{
    DFUNC(kprintf("[PPC] powerpc.library/AttemptSemaphoreSharedPPC(%08x)\n", SemaphorePPC));

    LONG result;
    struct TaskPPC* myTask = PowerPCBase->pp_ThisPPCProc;

    LockMutexPPC(&PowerPCBase->pp_Mutex);

    if (!(SemaphorePPC->ssppc_SS.ss_QueueCount + 1) || !(SemaphorePPC->ssppc_SS.ss_Owner) || (SemaphorePPC->ssppc_SS.ss_Owner == (struct Task*)myTask))
    {
        SemaphorePPC->ssppc_SS.ss_QueueCount += 1;
        SemaphorePPC->ssppc_SS.ss_NestCount += 1;
        result = ATTEMPT_SUCCESS;
    }
    else
    {
        result = ATTEMPT_FAILURE;
    }

    FreeMutexPPC(&PowerPCBase->pp_Mutex);

    return result;
}
