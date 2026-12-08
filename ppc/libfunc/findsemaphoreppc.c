#pragma pack(push,2)
#include <exec/types.h>
#include <exec/nodes.h>
#include <exec/lists.h>
#include <exec/memory.h>
#include <powerpc/powerpc.h>
#include <powerpc/semaphoresPPC.h>
#pragma pack(pop)

#include <stddef.h>

#include "../libfunc.h"
#include "../support.h"

#define DFUNC(x) x

struct SignalSemaphorePPC* L_FindSemaphorePPC(struct PrivatePPCBase* PowerPCBase, STRPTR name)
{
    DFUNC(kprintf("[PPC] powerpc.library/FindSemaphorePPC('%s')\n", name));

    L_ObtainSemaphorePPC(PowerPCBase, (struct SignalSemaphorePPC*)&PowerPCBase->pp_SemSemList);

    struct SignalSemaphorePPC* mySem = (struct SignalSemaphorePPC*)L_FindNamePPC(PowerPCBase, (struct List*)&PowerPCBase->pp_Semaphores, name);

    L_ReleaseSemaphorePPC(PowerPCBase, (struct SignalSemaphorePPC*)&PowerPCBase->pp_SemSemList);

    return mySem;
}