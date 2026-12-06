#include <exec/types.h>
#include <common/compiler.h>
#include <proto/powerpc.h>

#include "../powerpc.h"
#include "../constants.h"
#include "../libfunc.h"
#include "../powerpc_private.h"

#define DFUNC(x) x

struct TaskPPC* L_CreatePPCTask(REGARG(struct TagItem* TagItems, "a0"), REGARG(struct PrivatePPCBase* PowerPCBase, "a6"))
{
    struct PPCArgs pa;

    DFUNC(bug("[PPC] powerpc.library/CreatePPCTask(%08lx)\n", (ULONG)TagItems));

    pa.PP_Code      = PowerPCBase;
    pa.PP_Offset    = _LVOCreateTaskPPC;
    pa.PP_Flags     = 0;
    pa.PP_Stack     = 0;
    pa.PP_StackSize = 0;
    pa.PP_Regs[0]   = (ULONG) PowerPCBase;
    pa.PP_Regs[1]   = (ULONG) TagItems;

    RunPPC((APTR)&pa);

    return ((struct TaskPPC*)pa.PP_Regs[0]);
}
