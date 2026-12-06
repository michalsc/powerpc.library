#pragma pack(push,2)
#include <exec/types.h>
#include <exec/nodes.h>
#include <exec/lists.h>
#include <powerpc/powerpc.h>
#include <powerpc/powerpc_protos.h>
#pragma pack(pop)

#include "../support.h"
#include "../../src/powerpc.h"

#define DFUNC(x) x

void L_EndSnoopTask(struct PrivatePPCBase* PowerPCBase, ULONG id)
{
    DFUNC(kprintf("[PPC] powerpc.library/EndSnoopTask(%08x)\n", id));
    
    if (id)
    {
        ObtainSemaphorePPC((struct SignalSemaphorePPC*)&PowerPCBase->pp_SemSnoopList);

        RemovePPC((struct Node*)id);

        ReleaseSemaphorePPC((struct SignalSemaphorePPC*)&PowerPCBase->pp_SemSnoopList);

        FreeVec68K(PowerPCBase, (APTR)id);
    }
}
