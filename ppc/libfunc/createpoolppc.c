#pragma pack(push,2)
#include <exec/types.h>
#include <exec/nodes.h>
#include <exec/lists.h>
#include <powerpc/powerpc.h>
#pragma pack(pop)

#include "../support.h"
#include "../../src/powerpc.h"

#define DFUNC(x) x

APTR L_CreatePoolPPC(struct PPCBase*, ULONG flags, ULONG puddle_size, ULONG thres_size)
{
    DFUNC(kprintf("[PPC] powerpc.library/CreatePoolPPC(%08x, %08x, %08x)\n", puddle_size, thres_size, flags));
    while(1);
}
