#include <exec/types.h>
#include <powerpc/powerpc.h>
#include <common/compiler.h>
#include <proto/exec.h>

#include "../powerpc.h"

APTR L_AllocVec32(REGARG(ULONG bytesize, "d0"), REGARG(ULONG attributes, "d1"), REGARG(struct PrivatePPCBase * PPCBase, "a6"))
{
    struct ExecBase *SysBase;
    APTR buffer, alignedbuffer;

    if (PPCBase) SysBase = PPCBase->pp_Public.PPC_SysLib;
    else SysBase = *(struct ExecBase**)4UL;

    bytesize += 0x38;

    buffer = AllocVec(bytesize, attributes);

    if (buffer) {
        alignedbuffer = (APTR)(((ULONG)buffer + 31 + 8) & ~31);
        *(APTR*)((ULONG)alignedbuffer - 4) = buffer;
        return alignedbuffer;
    }

    return NULL;
}