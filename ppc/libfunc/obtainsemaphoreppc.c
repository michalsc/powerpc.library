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

void L_ObtainSemaphorePPC(struct PrivatePPCBase* PowerPCBase, struct SignalSemaphorePPC* SemaphorePPC)
{
    DFUNC(kprintf("[PPC] powerpc.library/ObtainSemaphorePPC(%08x)\n", SemaphorePPC));

    LockMutexPPC(&PowerPCBase->pp_Mutex);

    SemaphorePPC->ssppc_SS.ss_QueueCount += 1;

    struct TaskPPC* myTask = PowerPCBase->pp_ThisPPCProc;

    if ((SemaphorePPC->ssppc_SS.ss_QueueCount) && ((SemaphorePPC->ssppc_SS.ss_Owner != (struct Task*)myTask)))
    {
        struct SemWait myWait;
        myWait.sw_Task = myTask;
        myTask->tp_Task.tc_SigRecvd &= ~SIGF_SINGLE;

        L_AddTailPPC(PowerPCBase, (struct List*)&SemaphorePPC->ssppc_SS.ss_WaitQueue, (struct Node*)&myWait);

        FreeMutexPPC(&PowerPCBase->pp_Mutex);

        L_WaitPPC(PowerPCBase, SIGF_SINGLE);
    }
    else
    {
        SemaphorePPC->ssppc_SS.ss_Owner = (struct Task*)myTask;
        FreeMutexPPC(&PowerPCBase->pp_Mutex);
        SemaphorePPC->ssppc_SS.ss_NestCount += 1;
    }

    return;
}
