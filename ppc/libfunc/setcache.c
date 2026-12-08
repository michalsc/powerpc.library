#pragma pack(push,2)
#include <exec/types.h>
#include <exec/nodes.h>
#include <exec/lists.h>
#include <powerpc/powerpc.h>
#pragma pack(pop)

#include "../libfunc.h"
#include "../support.h"
#include "../../src/powerpc.h"
#include "../../src/constants.h"

#define DFUNC(x) x

void L_SetCache(struct PrivatePPCBase*, ULONG flags, APTR start, ULONG length)
{
    DFUNC(kprintf("[PPC] powerpc.library/SetCache(%x, %08x, %08x)\n", flags, start, length));

    struct SysCall sc;
    sc.sc_Function = SC_SETCACHE;
    sc.sc_Arg[0] = flags;
    sc.sc_Arg[1] = (ULONG)start;
    sc.sc_Arg[2] = length;

    SystemCall(&sc);   //in a handler, the kernel directly, as WarpOS (powerpc.p:11092-11103); REVIEW-LIB.md K1
}
