#include <exec/types.h>
#include <powerpc/powerpc.h>
#include <common/compiler.h>

#include "../powerpc.h"

ULONG L_GetCPU(REGARG(struct PrivatePPCBase* PowerPCBase, "a6"))
{
    (void)PowerPCBase;
    
    return CPUF_EMU68;
}
