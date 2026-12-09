/*
    Copyright © 2026 Michal Schulz <michal.schulz@gmx.de>
    https://github.com/michalsc

    This Source Code Form is subject to the terms of the
    Mozilla Public License, v. 2.0. If a copy of the MPL was not distributed
    with this file, You can obtain one at http://mozilla.org/MPL/2.0/.
*/

#pragma pack(push,2)
#include <exec/types.h>
#include <utility/tagitem.h>
#include <powerpc/powerpc.h>
#include "../../src/libstructs.h"
#pragma pack(pop)

#include "../support.h"
#include "../../src/powerpc.h"

#define DFUNC(x) x

void L_CauseInterrupt(struct PPCBase *)
{
    struct SysCall sc;
    //sc.sc_Function = SC_CAUSE;
    
    DFUNC(kprintf("[PPC] powerpc.library/CauseInterrupt() - not yet right!\n"));

    SystemCall(&sc);
}
