#include <exec/types.h>
#include <powerpc/powerpc.h>
#include <common/compiler.h>
#include <proto/exec.h>

#include "../powerpc.h"
#include "../xring.h"

void L_CausePPCInterrupt(REGARG(struct PrivatePPCBase* PowerPCBase, "a6"))
{
    struct ExecBase *SysBase = PowerPCBase->pp_Public.PPC_SysLib;
    
    Supervisor(xring_kick_ppc);
}
