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

#include "../support.h"

#define DFUNC(x) /* x */

void L_NewListPPC(struct PrivatePPCBase *, struct List *list)
{
    DFUNC(kprintf("[PPC] powerpc.library/NewListPPC(%08x)\n", list));

    union {
        struct List *l;
        struct Node *n;
    } u;
    u.l = list;

    list->lh_TailPred = u.n;
    list->lh_Tail = 0;
    list->lh_Head = (struct Node *)&list->lh_Tail;
}
