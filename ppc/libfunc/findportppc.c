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

struct MsgPortPPC* L_FindPortPPC(struct PrivatePPCBase* PowerPCBase, STRPTR name)
{
    DFUNC(kprintf("[PPC] powerpc.library/FindPortPPC('%s')\n", name));

    L_ObtainSemaphorePPC(PowerPCBase, (struct SignalSemaphorePPC*)&PowerPCBase->pp_SemPortList);

    struct MsgPortPPC* myPort = (struct MsgPortPPC*)L_FindNamePPC(PowerPCBase, (struct List*)&PowerPCBase->pp_Ports, name);

    L_ReleaseSemaphorePPC(PowerPCBase, (struct SignalSemaphorePPC*)&PowerPCBase->pp_SemPortList);

    return myPort;
}
