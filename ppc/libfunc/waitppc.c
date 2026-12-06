#pragma pack(push,2)
#include <exec/types.h>
#include <exec/nodes.h>
#include <exec/lists.h>
#include <powerpc/powerpc.h>
#include <powerpc/powerpc_protos.h>
#pragma pack(pop)

#include "../support.h"
#include "../../src/powerpc.h"
#include "../../src/constants.h"

#define DFUNC(x) x

ULONG L_WaitPPC(struct PrivatePPCBase* PowerPCBase, ULONG signals)
{
    DFUNC(kprintf("[PPC] powerpc.library/WaitPPC(%08x)\n", signals));

    struct TaskPPC* myTask = PowerPCBase->pp_ThisPPCProc;

    LockMutexPPC(&PowerPCBase->pp_Mutex);

    myTask->tp_Task.tc_SigWait = signals;
    ULONG maskSig;

    while(!(maskSig = myTask->tp_Task.tc_SigRecvd & signals))
    {
        FreeMutexPPC(&PowerPCBase->pp_Mutex);
        myTask->tp_Task.tc_State = TS_CHANGING;

        CauseDECInterrupt(PowerPCBase);

        while(*(volatile UBYTE*)(&myTask->tp_Task.tc_State) != TS_RUN);

        LockMutexPPC(&PowerPCBase->pp_Mutex);

        signals = myTask->tp_Task.tc_SigWait;
    }

    myTask->tp_Task.tc_SigRecvd ^= maskSig;

    FreeMutexPPC(&PowerPCBase->pp_Mutex);

    return maskSig;
}
