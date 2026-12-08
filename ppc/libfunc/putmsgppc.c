#pragma pack(push,2)
#include <exec/types.h>
#include <exec/nodes.h>
#include <exec/lists.h>
#include <powerpc/powerpc.h>
#include <powerpc/portsPPC.h>
#pragma pack(pop)

#include "../libfunc.h"
#include "../support.h"
#include "../../src/powerpc.h"

#define DFUNC(x) x

void L_PutMsgPPC(struct PrivatePPCBase* PowerPCBase, struct MsgPortPPC* port, struct Message* message)
{
    DFUNC(kprintf("[PPC] powerpc.library/PutMsgPPC(%08x, %08x)\n", port, message));

    if (PowerPCBase->pp_ExceptionMode)
    {
        /*
         * FROM AN EXCEPTION HANDLER, as WarpOS's .exc (powerpc.p:12487-12490,
         * :12523-12540): onto the port's internal list, without the semaphore
         * a handler cannot wait for. The next task to use the port has the
         * kernel move it onto mp_MsgList (MergeIntMsgs, HandleDeferred).
         * FIXES.md "#1 PART B DESIGNED", 1 Nov 2026.
         */
        message->mn_Node.ln_Type = NT_MESSAGE;
        L_AddTailPPC(PowerPCBase, &port->mp_IntMsg, (struct Node*)message);

        if ((port->mp_Port.mp_SigTask) && (!(port->mp_Port.mp_Flags & PF_ACTION)))
        {
            L_SignalPPC(PowerPCBase, port->mp_Port.mp_SigTask, (1 << port->mp_Port.mp_SigBit));
        }
        return;
    }

    L_ObtainSemaphorePPC(PowerPCBase, (struct SignalSemaphorePPC*)&port->mp_Semaphore);
    MergeIntMsgs(PowerPCBase, port);                    //a handler's messages first, as WarpOS

    message->mn_Node.ln_Type = NT_MESSAGE;

    L_AddTailPPC(PowerPCBase, (struct List*)&port->mp_Port.mp_MsgList, (struct Node*)message);

    if ((port->mp_Port.mp_SigTask) && (!(port->mp_Port.mp_Flags & PF_ACTION)))
    {
        L_SignalPPC(PowerPCBase, port->mp_Port.mp_SigTask, (1 << port->mp_Port.mp_SigBit));
    }

    L_ReleaseSemaphorePPC(PowerPCBase, (struct SignalSemaphorePPC*)&port->mp_Semaphore);

    return;
}