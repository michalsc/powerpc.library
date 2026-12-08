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

void L_VacatePPC(struct PrivatePPCBase* PowerPCBase, struct SignalSemaphorePPC* SemaphorePPC, struct SemaphoreMessage* SemaphoreMessage)
{
    DFUNC(kprintf("[PPC] powerpc.library/VacatePPC(%08x, %08x)\n", SemaphorePPC, SemaphoreMessage));

    ULONG myStore = (ULONG)&SemaphoreMessage->ssm_Message.mn_Node.ln_Type;
    *((ULONG*)(myStore)) = 0;                                           //R8: the whole waiter word at +8, not the local -- WarpOS "stw r0,SSR_WAITER" (powerpc.p:13918), 17.13b "stw r0,LN_TYPE" (ppcfunctions.p:5722)
    SemaphoreMessage->ssm_Semaphore = 0;

    LockMutexPPC(&PowerPCBase->pp_Mutex);

    struct Node* currMsg = (struct Node*)SemaphorePPC->ssppc_SS.ss_WaitQueue.mlh_Head;

    while (1)
    {
        if (currMsg == (struct Node*)SemaphoreMessage)
        {
            SemaphorePPC->ssppc_SS.ss_QueueCount -= 1;
            L_RemovePPC(PowerPCBase, currMsg);
            FreeMutexPPC(&PowerPCBase->pp_Mutex);
            L_ReplyMsgPPC(PowerPCBase, (struct Message*)SemaphoreMessage);
            break;
        }
        else
        {
            if(!(currMsg = currMsg->ln_Succ))
            {
                FreeMutexPPC(&PowerPCBase->pp_Mutex);
                L_ReleaseSemaphorePPC(PowerPCBase, SemaphorePPC);
                break;
            }
        }
    }
}
