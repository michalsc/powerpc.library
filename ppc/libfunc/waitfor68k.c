#pragma pack(push,2)
#include <exec/types.h>
#include <exec/nodes.h>
#include <exec/lists.h>
#include <powerpc/powerpc.h>
#include <powerpc/powerpc_protos.h>
#pragma pack(pop)

#include <stddef.h>

#include "../support.h"
#include "../../src/powerpc.h"
#include "../../src/msgframe.h"
#include "../../src/constants.h"

#define DFUNC(x) x

LONG L_WaitFor68K(struct PPCBase* , struct PPCArgs* PPStruct)
{
    DFUNC(kprintf("[PPC] powerpc.library/WaitFor68K(%08x) NOT IMPLEMENTED!\n", PPStruct));
    while(1);
}