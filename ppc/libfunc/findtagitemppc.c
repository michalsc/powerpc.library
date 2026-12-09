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

#define DFUNC(x) /* x */

struct TagItem * L_FindTagItemPPC(struct PrivatePPCBase *PowerPCBase, ULONG tag, struct TagItem *tagList)
{
    DFUNC(kprintf("[PPC] powerpc.library/FindTagItemPPC(%08x, %08x)\n", tag, tagList));

    struct TagItem *listPtr = tagList;
    struct TagItem *tagItem;

    while((tagItem = L_NextTagItemPPC(PowerPCBase, &listPtr)))
    {
        if (tagItem->ti_Data == tag)
            return tagItem;
    }
    
    return NULL;
}
