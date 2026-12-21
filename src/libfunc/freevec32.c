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
#include "../powerpc_private.h"

void L_FreeVec32(REGARG(APTR buffer, "a1"), REGARG(struct PrivatePPCBase *PPCBase, "a6"))
{
    struct ExecBase *SysBase;

    DFUNC(bug("[PPC] powerpc.library/FreeVec32(%08lx)\n", (ULONG)buffer));

    if (PPCBase) SysBase = PPCBase->pp_Public.PPC_SysLib;
    else SysBase = *(struct ExecBase**)4UL;

    APTR original = *(APTR*)((ULONG)buffer - 4);
    
    FreeVec(original);
}