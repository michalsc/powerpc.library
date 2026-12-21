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

#include "../support.h"
#include "../powerpc.h"
#include "../powerpc_private.h"

ULONG L_GetCPU(REGARG(struct PrivatePPCBase* PowerPCBase, "a6"))
{
    (void)PowerPCBase;

    DFUNC(bug("[PPC] powerpc.library/GetCPU()\n"));

    return CPUF_EMU68 | CPUF_G3;
}
