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
#include "../../src/constants.h"

void L_CauseInterrupt(struct PrivatePPCBase *PowerPCBase)
{
    DFUNC(kprintf("[PPC] powerpc.library/CauseInterrupt()\n"));

    /*
        Runs the EXCF_INTERRUPT handlers and returns after they ran, as the autodoc
        promises. WarpOS and Hedeon's library arm the decrementer and spin until its
        exception has run them; here a system call runs them synchronously (see
        VEC_SYSTEMCALL, SC_CAUSEINT): no supervisor switch, no busy wait, no
        decrementer handlers or scheduler tick as a side effect. From inside an
        exception handler it does nothing, as 17.13b and Hedeon's version.
    */
    if (PowerPCBase->pp_ExceptionMode)
        return;

    struct SysCall sc;
    sc.sc_Function = SC_CAUSEINT;

    SystemCall(&sc);
}
