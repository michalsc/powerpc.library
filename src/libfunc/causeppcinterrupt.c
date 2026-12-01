#include <exec/types.h>
#include <powerpc/powerpc.h>
#include <common/compiler.h>
#include <proto/exec.h>

#include "../powerpc.h"
#include "../xring.h"
#include "../powerpc_private.h"

#define DFUNC(x) x

void L_CausePPCInterrupt(REGARG(struct PrivatePPCBase* PowerPCBase, "a6"))
{
    struct ExecBase *SysBase = PowerPCBase->pp_Public.PPC_SysLib;
    
    DFUNC(bug("[PPC] powerpc.library/CausePPCInterrupt()\n"));

    Supervisor(xring_kick_ppc);
}
