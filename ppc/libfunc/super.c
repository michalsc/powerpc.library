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
#include "../../src/constants.h"

#define DFUNC(x) x

ULONG L_Super(struct PrivatePPCBase *)
{
    ULONG key;

    DFUNC(kprintf("[PPC] powerpc.library/Super()\n"));

    asm volatile(".globl L_Super_Addr\n\tlis 4, %1; ori 4, 4, %2;\nL_Super_Addr: mfpvr %0":
                    "=r"(key):
                    "i"(SUPERKEY >> 16), "i"(SUPERKEY & 0xffff):
                    "r4");

    return key;
}
