#pragma pack(push,2)
#include <exec/types.h>
#include <exec/nodes.h>
#include <exec/lists.h>
#include <powerpc/powerpc.h>
#pragma pack(pop)

#include "../support.h"
#include "../../src/powerpc.h"

#define DFUNC(x) x

LONG L_FreeVecPPC(struct PPCBase*, APTR memblock)
{
    DFUNC(kprintf("[PPC] powerpc.library/FreeVecPPC(%08x) NOT IMPLEMENTED!\n", memblock));
    while(1);
}
