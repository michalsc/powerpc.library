/*
    Copyright © 2026 Michal Schulz <michal.schulz@gmx.de>
    https://github.com/michalsc

    This Source Code Form is subject to the terms of the
    Mozilla Public License, v. 2.0. If a copy of the MPL was not distributed
    with this file, You can obtain one at http://mozilla.org/MPL/2.0/.
*/

#pragma pack(push,2)
#include <exec/types.h>
#include <devices/timer.h>
#include <powerpc/powerpc.h>
#pragma pack(pop)

#include "../support.h"
#include "../../src/powerpc.h"

#define DFUNC(x) x

void L_User(struct PrivatePPCBase *, ULONG key)
{
    DFUNC(kprintf("[PPC] powerpc.library/User(%08x)\n", key));

    if (key == 0) {
        ULONG msr = getMSR();
        msr |= MSR_PR;
        setMSR(msr);
    }
}
