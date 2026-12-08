#pragma pack(push,2)
#include <exec/types.h>
#include <exec/nodes.h>
#include <exec/lists.h>
#include <powerpc/powerpc.h>
#include <powerpc/memoryPPC.h>
#pragma pack(pop)

#include "../libfunc.h"
#include "../support.h"
#include "../../src/powerpc.h"
#include "../../src/constants.h"

#define DFUNC(x) x

LONG L_FreeVecPPC(struct PrivatePPCBase* PowerPCBase, APTR memblock)
{
    DFUNC(kprintf("[PPC] powerpc.library/FreeVecPPC(%08x)\n", memblock));
    
    if (memblock)
    {
        ULONG* myMemblock = memblock;
        if (myMemblock[-4] != MAGIC_COOKIE)
        {
            HaltError(ERR_ECOR);
        }
        else
        {
            L_FreePooledPPC(PowerPCBase, (APTR)myMemblock[-2], (APTR)myMemblock[-3], myMemblock[-1]);
        }
    }

    return MEMERR_SUCCESS;
}
