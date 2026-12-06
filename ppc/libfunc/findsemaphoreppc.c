#pragma pack(push,2)
#include <exec/types.h>
#include <exec/nodes.h>
#include <exec/lists.h>
#include <exec/memory.h>
#include <powerpc/powerpc.h>
#include <powerpc/semaphoresPPC.h>
#include <powerpc/powerpc_protos.h>
#pragma pack(pop)

#include <stddef.h>

#include "../support.h"

#define DFUNC(x) x

struct SignalSemaphorePPC* L_FindSemaphorePPC(struct PrivatePPCBase* PowerPCBase, STRPTR name)
{
    DFUNC(kprintf("[PPC] powerpc.library/FindSemaphorePPC('%s')\n", name));

    ObtainSemaphorePPC((struct SignalSemaphorePPC*)&PowerPCBase->pp_SemSemList);

    struct SignalSemaphorePPC* mySem = (struct SignalSemaphorePPC*)FindNamePPC((struct List*)&PowerPCBase->pp_Semaphores, name);

    ReleaseSemaphorePPC((struct SignalSemaphorePPC*)&PowerPCBase->pp_SemSemList);

    return mySem;
}