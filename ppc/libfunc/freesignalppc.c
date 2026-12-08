#pragma pack(push,2)
#include <exec/types.h>
#include <exec/nodes.h>
#include <exec/lists.h>
#include <powerpc/powerpc.h>
#pragma pack(pop)

#include "../support.h"
#include "../../src/powerpc.h"

#define DFUNC(x) x

void L_FreeSignalPPC(struct PrivatePPCBase* PowerPCBase, LONG signum)
{
    DFUNC(kprintf("[PPC] powerpc.library/FreeSignalPPC(%08x)\n", signum));

    BYTE testSig = (BYTE)signum;
    
    if (!(testSig == -1))
    {
        PowerPCBase->pp_ThisPPCProc->tp_Task.tc_SigAlloc &= ~(1<<signum);
        struct TaskLink* taskLink = &PowerPCBase->pp_ThisPPCProc->tp_Link;
        taskLink->tl_Sig &= ~(1<<signum);
    }

    return;
}
