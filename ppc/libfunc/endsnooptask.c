#pragma pack(push,2)
#include <exec/types.h>
#include <exec/nodes.h>
#include <exec/lists.h>
#include <powerpc/powerpc.h>
#pragma pack(pop)

#include "../libfunc.h"
#include "../support.h"
#include "../../src/powerpc.h"

#define DFUNC(x) x

void L_EndSnoopTask(struct PrivatePPCBase* PowerPCBase, ULONG id)
{
    DFUNC(kprintf("[PPC] powerpc.library/EndSnoopTask(%08x)\n", id));
    
    if (id)
    {
        L_ObtainSemaphorePPC(PowerPCBase, (struct SignalSemaphorePPC*)&PowerPCBase->pp_SemSnoopList);

        L_RemovePPC(PowerPCBase, (struct Node*)id);

        L_ReleaseSemaphorePPC(PowerPCBase, (struct SignalSemaphorePPC*)&PowerPCBase->pp_SemSnoopList);

        FreeVec68K(PowerPCBase, (APTR)id);
    }
}
