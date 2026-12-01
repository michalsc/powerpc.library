#include <exec/types.h>
#include <common/compiler.h>
#include <proto/powerpc.h>

#include "../powerpc.h"
#include "../constants.h"
#include "../libfunc.h"

ULONG L_GetPPCState(REGARG(struct PrivatePPCBase* PowerPCBase, "a6"))
{
    struct PPCArgs pa;
    LONG status;
    ULONG result = 0;

    pa.PP_Code      = PowerPCBase;
    pa.PP_Offset    = _LVOSetHardware;
    pa.PP_Flags     = 0;
    pa.PP_Stack     = 0;
    pa.PP_StackSize = 0;
    pa.PP_Regs[0]   = (ULONG) PowerPCBase;
    pa.PP_Regs[1]   = HW_PPCSTATE;

    if (!(status = RunPPC((APTR)&pa)))
    {
        result = pa.PP_Regs[0];
    }

    return result;
}