#include <exec/types.h>
#include <powerpc/powerpc.h>
#include <common/compiler.h>
#include <proto/exec.h>

#include "../powerpc.h"
#include "../powerpc_private.h"

#define DFUNC(x) x

void L_FreeVec32(REGARG(APTR buffer, "a1"), REGARG(struct PrivatePPCBase *PPCBase, "a6"))
{
    struct ExecBase *SysBase;

    DFUNC(bug("[PPC] powerpc.library/FreeVec32(%08lx)\n", (ULONG)buffer));

    if (PPCBase) SysBase = PPCBase->pp_Public.PPC_SysLib;
    else SysBase = *(struct ExecBase**)4UL;

    APTR original = *(APTR*)((ULONG)buffer - 4);
    
    FreeVec(original);
}