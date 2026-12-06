#pragma pack(push,2)
#include <exec/types.h>
#include <exec/nodes.h>
#include <exec/lists.h>
#include <powerpc/powerpc.h>
#include <devices/timer.h>
#pragma pack(pop)

#include "../support.h"
#include "../../src/powerpc.h"

#define DFUNC(x) x

void L_GetSysTimePPC(struct PPCBase*, struct timeval* timeval)
{
    DFUNC(kprintf("[PPC] powerpc.library/GetSysTimePPC(%08x) NOT IMPLEMENTED!\n", timeval));
    while(1);
}
