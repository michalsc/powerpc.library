
#pragma pack(push,2)
#include <exec/types.h>
#include <exec/nodes.h>
#include <exec/lists.h>
#include <powerpc/powerpc.h>
#pragma pack(pop)

#include "../support.h"
#include "../../src/powerpc.h"

#define DFUNC(x) x

LONG L_AllocSignalPPC(struct PPCBase *PowerPCBase, LONG signum)
{
    struct PrivatePPCBase* privPowerPCBase = (struct PrivatePPCBase*)PowerPCBase;
    DFUNC(kprintf("[PPC] powerpc.library/AllocSignalPPC(%08x)\n", signum));

    LONG resAlloc, testAlloc;

    ULONG myAlloc = privPowerPCBase->pp_ThisPPCProc->tp_Task.tc_SigAlloc;

    if (!((BYTE)signum == -1))
    {
        ULONG testAlloc = 1 << signum;
        resAlloc = signum;
        if (testAlloc & myAlloc)
        {
            resAlloc = -1;
        }
    }
    else
    {
        resAlloc = 0x1f;
        do
        {
            testAlloc = 1 << resAlloc;
            if (!(testAlloc & myAlloc))
            {
                break;
            }
        resAlloc--;
        } while(resAlloc > -1);
    }

    if (resAlloc > -1)
    {
        privPowerPCBase->pp_ThisPPCProc->tp_Task.tc_SigAlloc |= 1 << resAlloc;

        LockMutexPPC(&privPowerPCBase->pp_Mutex);
        privPowerPCBase->pp_ThisPPCProc->tp_Task.tc_SigRecvd &= ~(1 << resAlloc);
        privPowerPCBase->pp_ThisPPCProc->tp_Task.tc_SigWait &= ~(1 << resAlloc);
        FreeMutexPPC(&privPowerPCBase->pp_Mutex);
    }

    return resAlloc;
}
