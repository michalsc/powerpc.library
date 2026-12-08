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

void L_ProcurePPC(struct PrivatePPCBase* PowerPCBase, struct SignalSemaphorePPC* SemaphorePPC, struct SemaphoreMessage* SemaphoreMessage)
{
    DFUNC(kprintf("[PPC] powerpc.library/ProcurePPC(%08x, %08x)\n", SemaphorePPC, SemaphoreMessage));

    SemaphoreMessage->ssm_Semaphore = (struct SignalSemaphore*)PowerPCBase->pp_ThisPPCProc;

    struct TaskPPC* owner = PowerPCBase->pp_ThisPPCProc;

    ULONG myStore = (ULONG)&SemaphoreMessage->ssm_Message.mn_Node.ln_Type;

    if ((*((ULONG*)(myStore)) = (ULONG)SemaphoreMessage->ssm_Message.mn_Node.ln_Name) != 0)
    {
        owner = NULL;
    }

    LockMutexPPC(&PowerPCBase->pp_Mutex);

    //R7: ONE increment; granted if it was free or its owner already is ours (the task, or NULL for a shared procure), queued otherwise -- as WarpOS (powerpc.p:13867-13890) and 17.13b (ppcfunctions.p:5655-5686). FIXES.md "CODE REVIEW OF lib/"
    if ((SemaphorePPC->ssppc_SS.ss_QueueCount += 1) && (SemaphorePPC->ssppc_SS.ss_Owner != (struct Task*)owner))
    {
        L_AddTailPPC(PowerPCBase, (struct List*)&SemaphorePPC->ssppc_SS.ss_WaitQueue, (struct Node*)SemaphoreMessage);
        FreeMutexPPC(&PowerPCBase->pp_Mutex);
    }
    else
    {
        if (!(SemaphorePPC->ssppc_SS.ss_QueueCount))                       //it was free: WarpOS "stw r28,SS_OWNER" (:13872)
        {
            SemaphorePPC->ssppc_SS.ss_Owner = (struct Task*)owner;
        }
        SemaphoreMessage->ssm_Semaphore = (struct SignalSemaphore*)SemaphorePPC;
        *((ULONG*)(myStore)) = 0;                                           //the whole waiter word at +8: WarpOS "stw r0,SSR_WAITER" (:13876), 17.13b "stw r0,LN_TYPE" (:5663)
        SemaphorePPC->ssppc_SS.ss_NestCount += 1;
        FreeMutexPPC(&PowerPCBase->pp_Mutex);
        L_ReplyMsgPPC(PowerPCBase, (struct Message*)SemaphoreMessage);
    }
}
