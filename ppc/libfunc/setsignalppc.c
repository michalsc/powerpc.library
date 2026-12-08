#pragma pack(push,2)
#include <exec/types.h>
#include <exec/nodes.h>
#include <exec/lists.h>
#include <powerpc/powerpc.h>
#pragma pack(pop)

#include "../support.h"
#include "../../src/powerpc.h"

#define DFUNC(x) x

ULONG L_SetSignalPPC(struct PrivatePPCBase* PowerPCBase, ULONG signals, ULONG mask)
{
    struct PrivatePPCBase* privPowerPCBase = (struct PrivatePPCBase*)PowerPCBase;

    DFUNC(kprintf("[PPC] powerpc.library/SetSignalPPC(%08x, %08x)\n", signals, mask));

    struct TaskPPC* myTask = privPowerPCBase->pp_ThisPPCProc;
    LockMutexPPC(&privPowerPCBase->pp_Mutex);

    ULONG oldSig = myTask->tp_Task.tc_SigRecvd;
    myTask->tp_Task.tc_SigRecvd = (signals & mask) | (oldSig & ~mask);  //X1: oldSig is RETURNED, so it must not change. "oldSig &= ~mask" returned the old signals with the changed bits cleared, and "SetSignalPPC(0, mask) & mask" -- the usual Ctrl-C poll -- was always 0. WarpOS returns the untouched old value ("andc r7,r31,r5" on a copy, then r31, powerpc.p:10673-10700). REVIEW-LIB.md X1

    FreeMutexPPC(&privPowerPCBase->pp_Mutex);

    CheckExcSignal(privPowerPCBase, myTask, 0);

    return oldSig;
}