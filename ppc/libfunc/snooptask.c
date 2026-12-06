#pragma pack(push,2)
#include <exec/types.h>
#include <exec/nodes.h>
#include <exec/lists.h>
#include <powerpc/powerpc.h>
#pragma pack(pop)

#include "../support.h"
#include "../../src/powerpc.h"

#define DFUNC(x) x

ULONG L_SnoopTask(struct PPCBase*, struct TagItem* taglist)
{
    DFUNC(kprintf("[PPC] powerpc.library/SnoopTask(%08x) NOT IMPLEMENTED!\n", taglist));
    while(1);
}
