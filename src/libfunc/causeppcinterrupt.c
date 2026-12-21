/*
    Copyright © 2026 Michal Schulz <michal.schulz@gmx.de>
    https://github.com/michalsc

    This Source Code Form is subject to the terms of the
    Mozilla Public License, v. 2.0. If a copy of the MPL was not distributed
    with this file, You can obtain one at http://mozilla.org/MPL/2.0/.
*/

#include <exec/types.h>
#include <powerpc/powerpc.h>
#include <common/compiler.h>
#include <proto/exec.h>

#include "../support.h"
#include "../powerpc.h"
#include "../xring.h"
#include "../powerpc_private.h"

void L_CausePPCInterrupt(REGARG(struct PrivatePPCBase* PowerPCBase, "a6"))
{
    struct ExecBase *SysBase = PowerPCBase->pp_Public.PPC_SysLib;
    
    DFUNC(bug("[PPC] powerpc.library/CausePPCInterrupt()\n"));

    /*
        Emu68 has a single m68k -> PPC kick, shared with the message rings. The flag
        tells VEC_EXTERNAL that this kick is CausePPCInterrupt; Emu68 orders the
        store before the kick (DSB ISHST before SEV). Calls that arrive before the
        PPC takes the interrupt merge into one, like a hardware doorbell bit.
    */
    PowerPCBase->pp_ExternalInt68K = 1;

    Supervisor(xring_kick_ppc);
}
