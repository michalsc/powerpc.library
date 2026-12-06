#include <exec/types.h>
#include <common/compiler.h>
#include <proto/powerpc.h>

#include "../powerpc.h"
#include "../constants.h"
#include "../libfunc.h"
#include "../powerpc_private.h"

#define DFUNC(x) x

void L_PowerDebugMode(REGARG(ULONG debuglevel, "d0"), REGARG(struct PrivatePPCBase* PowerPCBase, "a6"))
{
    struct PPCArgs pa;

    DFUNC(bug("[PPC] powerpc.library/PowerDebugMode(%08lx)\n", debuglevel));

    if (debuglevel > 3)
    {
        return;
    }

    pa.PP_Code      = PowerPCBase;
    pa.PP_Offset    = _LVOSetHardware;
    pa.PP_Flags     = 0;
    pa.PP_Stack     = 0;
    pa.PP_StackSize = 0;
    pa.PP_Regs[0]   = (ULONG) PowerPCBase;
    pa.PP_Regs[1]   = HW_SETDEBUGMODE;
    pa.PP_Regs[8]   = debuglevel;

    RunPPC((APTR)&pa);

    return;
}