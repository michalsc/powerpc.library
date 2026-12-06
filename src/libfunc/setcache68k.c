#include <exec/types.h>
#include <powerpc/powerpc.h>
#include <common/compiler.h>
#include <proto/exec.h>

#include "../powerpc.h"
#include "../powerpc_private.h"

#define DFUNC(x) x

void L_SetCache68K(REGARG(ULONG cacheflags, "d0"), REGARG(APTR start, "a0"), REGARG(ULONG length, "d1"), REGARG(struct PPCBase* PowerPCBase, "a6"))
{
    struct ExecBase* SysBase = PowerPCBase->PPC_SysLib;

    DFUNC(bug("[PPC] powerpc.library/SetCache68K(%08lx, %08lx, %08lx)\n", cacheflags, (ULONG)start, length));

    switch (cacheflags)
    {
        case CACHE_DCACHEOFF:
        {
            CacheControl(0,CACRF_EnableD);
            break;
        }
        case CACHE_DCACHEON:
        {
            CacheControl(CACRF_EnableD, CACRF_EnableD);
            break;
        }
        case CACHE_ICACHEOFF:
        {
            CacheControl(0, CACRF_EnableI);
            break;
        }
        case CACHE_ICACHEON:
        {
            CacheControl(CACRF_EnableI, CACRF_EnableI);
            break;
        }
        case CACHE_DCACHEFLUSH:
        case CACHE_DCACHEINV:
        {
            if(start && length)
            {
                CacheClearE(start, length, CACRF_ClearD);
            }
            else
            {
                CacheClearU();
            }
            break;

        }
        case CACHE_ICACHEINV:
        {
            if(start && length)
            {
                CacheClearE(start, length, CACRF_ClearI);
            }
            else
            {
                CacheClearU();
            }
            break;
        }
    }
    return;
}