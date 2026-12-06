#pragma pack(push,2)
#include <exec/types.h>
#include <exec/nodes.h>
#include <exec/lists.h>
#include <powerpc/powerpc.h>
#pragma pack(pop)

#include "../support.h"
#include "../../src/powerpc.h"

#define DFUNC(x) x

void L_EndSnoopTask(struct PPCBase*, ULONG id)
{
    DFUNC(kprintf("[PPC] powerpc.library/EndSnoopTask(%08x) NOT IMPLEMENTED!\n", id));
    while(1);
}
