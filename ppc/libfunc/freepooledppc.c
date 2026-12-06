#pragma pack(push,2)
#include <exec/types.h>
#include <exec/nodes.h>
#include <exec/lists.h>
#include <powerpc/powerpc.h>
#pragma pack(pop)

#include "../support.h"
#include "../../src/powerpc.h"

#define DFUNC(x) x

void L_FreePooledPPC(struct PPCBase*, APTR poolheader, APTR ptr, ULONG size)
{
    DFUNC(kprintf("[PPC] powerpc.library/FreePooledPPC(%08x, %08x, %08x, %08x)\n", poolheader, ptr, size, 0));
    while(1);
}
