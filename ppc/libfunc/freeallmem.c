#pragma pack(push,2)
#include <exec/types.h>
#include <exec/nodes.h>
#include <exec/lists.h>
#include <powerpc/powerpc.h>
#pragma pack(pop)

#include "../support.h"
#include "../../src/powerpc.h"

#define DFUNC(x) x

void L_FreeAllMem(struct PPCBase*)
{
    DFUNC(kprintf("[PPC] powerpc.library/FreeAllMem() NOT IMPLEMENTED!\n"));
    while(1);
}
