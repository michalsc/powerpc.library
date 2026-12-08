#pragma pack(push,2)
#include <exec/types.h>
#include <exec/nodes.h>
#include <exec/lists.h>
#include <exec/memory.h>
#include <powerpc/powerpc.h>
#include <powerpc/portsPPC.h>
#pragma pack(pop)

#include "../libfunc.h"
#include "../support.h"
#include "../../src/powerpc.h"
#include "../../src/constants.h"

#define DFUNC(x) x

struct Message* L_WaitPortPPC(struct PrivatePPCBase* PowerPCBase, struct MsgPortPPC* port)
{
    DFUNC(kprintf("[PPC] powerpc.library/WaitPortPPC(%08x)\n", port));

    L_ObtainSemaphorePPC(PowerPCBase, (struct SignalSemaphorePPC*)&port->mp_Semaphore);
    MergeIntMsgs(PowerPCBase, port);                    //a handler's messages first, as WarpOS (powerpc.p:12375-12399)

    volatile struct Message* topMsg = (struct Message*)port->mp_Port.mp_MsgList.lh_Head;

    while (!(topMsg->mn_Node.ln_Succ))
    {
        ULONG waitSig = 1 << (port->mp_Port.mp_SigBit);

        L_ReleaseSemaphorePPC(PowerPCBase, (struct SignalSemaphorePPC*)&port->mp_Semaphore);

        L_WaitPPC(PowerPCBase, waitSig);

        L_ObtainSemaphorePPC(PowerPCBase, (struct SignalSemaphorePPC*)&port->mp_Semaphore);
        MergeIntMsgs(PowerPCBase, port);                //and after the wait (powerpc.p:12418-12444)

        topMsg = (struct Message*)port->mp_Port.mp_MsgList.lh_Head;
    }

    L_ReleaseSemaphorePPC(PowerPCBase, (struct SignalSemaphorePPC*)&port->mp_Semaphore);

    return (struct Message*)topMsg;
}
