/*
    Copyright © 2026 Michal Schulz <michal.schulz@gmx.de>
    https://github.com/michalsc

    This Source Code Form is subject to the terms of the
    Mozilla Public License, v. 2.0. If a copy of the MPL was not distributed
    with this file, You can obtain one at http://mozilla.org/MPL/2.0/.
*/

#pragma pack(push,2)
#include <exec/types.h>
#include <exec/nodes.h>
#include <exec/lists.h>
#include <powerpc/powerpc.h>
#pragma pack(pop)

#include "../libfunc.h"
#include "../support.h"
#include "../../src/powerpc.h"
#include "../../src/libstructs.h"

/*
    Frees everything the calling task allocated with AllocVecPPC (WarpOS semantics;
    Dennis' library leaves it empty). AllocVecPPC allocates from per-task pools on
    tp_TaskPools, created with puddle size 0x80200 and threshold 0x40020 (see
    allocvecppc.c), so deleting those pools frees all its blocks. A pool the program
    created itself with exactly these sizes would go too -- AllocVecPPC already takes
    such a pool as its own today.
*/
void L_FreeAllMem(struct PrivatePPCBase* PowerPCBase)
{
    DFUNC(kprintf("[PPC] powerpc.library/FreeAllMem()\n"));

    struct poolHeader* currPool = (struct poolHeader*)PowerPCBase->pp_ThisPPCProc->tp_TaskPools.lh_Head;
    struct poolHeader* nextPool;

    while ((nextPool = (struct poolHeader*)currPool->ph_Node.mln_Succ) != NULL)
    {
        if ((currPool->ph_ThresholdSize == 0x40020) && (currPool->ph_PuddleSize == 0x80200))
        {
            L_DeletePoolPPC(PowerPCBase, currPool);
        }
        currPool = nextPool;
    }
}
