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

APTR L_AllocVec32(REGARG(ULONG bytesize, "d0"), REGARG(ULONG attributes, "d1"), REGARG(struct PrivatePPCBase * PPCBase, "a6"))
{
    struct ExecBase *SysBase;
    APTR buffer, alignedbuffer;

    DFUNC(bug("[PPC] powerpc.library/AllocVec32(%08lx, %08lx)\n", bytesize, attributes));

    if (PPCBase) SysBase = PPCBase->pp_Public.PPC_SysLib;
    else SysBase = *(struct ExecBase**)4UL;

    bytesize += 0x38;

    buffer = AllocVec(bytesize, attributes);

    if (buffer) {
        alignedbuffer = (APTR)(((ULONG)buffer + 31 + 8) & ~31);
        *(APTR*)((ULONG)alignedbuffer - 4) = buffer;
        return alignedbuffer;
    }

    return NULL;
}