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

ULONG L_GetTagDataPPC(struct PrivatePPCBase *PowerPCBase, ULONG tag, ULONG defaultValue, struct TagItem *tagList)
{
    struct TagItem *tagItem = L_FindTagItemPPC(PowerPCBase, tag, tagList);

    if (tagItem != NULL) return tagItem->ti_Data;
    else return defaultValue;
}
