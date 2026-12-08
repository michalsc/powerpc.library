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

void L_DeleteMsgPortPPC(struct PrivatePPCBase* PowerPCBase, struct MsgPortPPC* port)
{
    DFUNC(kprintf("[PPC] powerpc.library/DeleteMsgPortPPC(%08x)\n", port));

    if(port)
    {
        L_FreeSemaphorePPC(PowerPCBase, (struct SignalSemaphorePPC*)&port->mp_Semaphore);
        L_FreeSignalPPC(PowerPCBase, port->mp_Port.mp_SigBit);
        FreeVec68K(PowerPCBase, port);
    }
    return;
}
