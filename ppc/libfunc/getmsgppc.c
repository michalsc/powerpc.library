#pragma pack(push,2)
#include <exec/types.h>
#include <exec/nodes.h>
#include <exec/lists.h>
#include <powerpc/powerpc.h>
#include <powerpc/powerpc_protos.h>
#include <powerpc/portsPPC.h>
#pragma pack(pop)

#include "../support.h"
#include "../../src/powerpc.h"

#define DFUNC(x) x

struct Message* L_GetMsgPPC(struct PrivatePPCBase* PowerPCBase, struct MsgPortPPC* port)
{
    DFUNC(kprintf("[PPC] powerpc.library/GetMsgPPC(%08x)\n", port));

    ObtainSemaphorePPC((struct SignalSemaphorePPC*)&port->mp_Semaphore);
    MergeIntMsgs(PowerPCBase, port);                    //a handler's messages first, as WarpOS (powerpc.p:12579-12603)

    struct Message* myMsg = (struct Message*)RemHeadPPC((struct List*)&port->mp_Port.mp_MsgList);

    ReleaseSemaphorePPC((struct SignalSemaphorePPC*)&port->mp_Semaphore);

    return myMsg;
}
