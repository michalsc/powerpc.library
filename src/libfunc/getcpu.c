#include <exec/types.h>
#include <powerpc/powerpc.h>
#include <common/compiler.h>

#include "../powerpc.h"
#include "../powerpc_private.h"

#define DFUNC(x) x

ULONG L_GetCPU(REGARG(struct PrivatePPCBase* PowerPCBase, "a6"))
{
    (void)PowerPCBase;

    DFUNC(bug("[PPC] powerpc.library/GetCPU()\n"));

    return CPUF_EMU68;
}
