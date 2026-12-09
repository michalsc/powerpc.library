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
#pragma pack(pop)

#include "../libfunc.h"
#include "../support.h"
#include "../../src/powerpc.h"

#define DFUNC(x) x

void L_GetInfo(struct PrivatePPCBase *PowerPCBase, struct TagItem *tagList)
{
    DFUNC(kprintf("[PPC] powerpc.library/GetInfo(%08x)\n", tagList));

    struct PrivatePPCBase *base = (struct PrivatePPCBase *)PowerPCBase;
    struct TagItem *listPtr = tagList;
    struct TagItem *tagItem;

    while((tagItem = L_NextTagItemPPC(PowerPCBase, &listPtr)))
    {
        switch(tagItem->ti_Tag) {
            case GETINFO_CPU:
                tagItem->ti_Data = CPUF_EMU68;
                break;
            case GETINFO_PVR:
                tagItem->ti_Data = base->pp_pvr;
                break;
            case GETINFO_ICACHE:
                tagItem->ti_Data = CACHEF_ON_UNLOCKED;
                break;
            case GETINFO_DCACHE:
                tagItem->ti_Data = CACHEF_ON_UNLOCKED;
                break;
            case GETINFO_PAGETABLE:
                tagItem->ti_Data = -1;  /* No user available MMU */
                break;
            case GETINFO_TABLESIZE:
                tagItem->ti_Data = 0;   /* No user available MMU */
                break;
            case GETINFO_BUSCLOCK:
                tagItem->ti_Data = base->pp_BusClock;   /* 4 * timebase frequency */
                break;
            case GETINFO_CPUCLOCK:
                /* TODO */
                break;
            case GETINFO_CPULOAD:
                /* TODO */
                break;
            case GETINFO_SYSTEMLOAD:
                /* TODO */
                break;
            default:
                DFUNC(kprintf("[PPC]  Don't know what to do with tag %08x\n", tagItem->ti_Tag));
                break;
        }
    }
}
