#pragma pack(push,2)
#include <exec/types.h>
#include <exec/nodes.h>
#include <exec/lists.h>
#include <powerpc/powerpc.h>
#pragma pack(pop)

#include "../support.h"
#include "../../src/powerpc.h"

#define DFUNC(x) x

APTR L_AllocVecPPC(struct PPCBase*, ULONG size, ULONG flags, ULONG align)
{
    DFUNC(kprintf("[PPC] powerpc.library/AllocVecPPC(%08x, %08x, %08x) NOT IMPLEMENTED!\n", size, flags, align));
    while(1);
}
