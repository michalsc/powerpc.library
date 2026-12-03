
#pragma pack(push,2)
#include <exec/types.h>
#include <exec/nodes.h>
#include <exec/lists.h>
#include <powerpc/powerpc.h>
#pragma pack(pop)

#include "support.h"
#include "../src/powerpc.h"

#define DFUNC(x) x

void ForbidPPC(struct PrivatePPCBase *PPCBase)
{
    DFUNC(kprintf("[PPC] powerpc.library/ForbidPPC()\n"));

    PPCBase->pp_FlagForbid = 1;
}

void PermitPPC(struct PrivatePPCBase *PPCBase)
{
    DFUNC(kprintf("[PPC] powerpc.library/PermitPPC()\n"));

    PPCBase->pp_FlagForbid = 0;
}
