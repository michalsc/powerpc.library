#pragma pack(push,2)
#include <exec/types.h>
#include <exec/nodes.h>
#include <exec/lists.h>
#include <powerpc/powerpc.h>
#pragma pack(pop)

#include "../support.h"
#include "../../src/powerpc.h"

#define DFUNC(x) x

APTR L_AllocPooledPPC(struct PPCBase*, APTR poolheader, ULONG size)
{
    DFUNC(kprintf("[PPC] powerpc.library/AllocPooledPPC(%08x, %08x)\n", poolheader, size));
    while(1);
}
