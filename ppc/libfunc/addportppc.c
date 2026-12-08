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

void L_AddPortPPC(struct PrivatePPCBase* PowerPCBase, struct MsgPortPPC* port)
{
    DFUNC(kprintf("[PPC] powerpc.library/AddPortPPC(%08x)\n", port));

    L_NewListPPC(PowerPCBase, (struct List*)&port->mp_Port.mp_MsgList);

    L_ObtainSemaphorePPC(PowerPCBase, (struct SignalSemaphorePPC*)&PowerPCBase->pp_SemPortList);

    L_EnqueuePPC(PowerPCBase, (struct List*)&PowerPCBase->pp_Ports, (struct Node*)port);

    L_ReleaseSemaphorePPC(PowerPCBase, (struct SignalSemaphorePPC*)&PowerPCBase->pp_SemPortList);
}
