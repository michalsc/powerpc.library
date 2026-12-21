/*
    Copyright © 2026 Michal Schulz <michal.schulz@gmx.de>
    https://github.com/michalsc

    This Source Code Form is subject to the terms of the
    Mozilla Public License, v. 2.0. If a copy of the MPL was not distributed
    with this file, You can obtain one at http://mozilla.org/MPL/2.0/.
*/

#ifndef _SUPPORT_H
#define _SUPPORT_H

#include <exec/tasks.h>
#include <utility/tagitem.h>
#include <common/compiler.h>

#include "powerpc.h"

#define DFUNC(x) /* x */
#define DERR(x) x
#define D(x) x
#define DTRACE(x) /* x */   /* PPC <-> 68k round-trip trace, set to the comment form when done */

enum {
    TASKTAG_NAME = TAG_USER,
    TASKTAG_AFFINITY,
    TASKTAG_PRI,
    TASKTAG_PC,
    TASKTAG_STACKSIZE,
    TASKTAG_USERDATA,
    TASKTAG_ARG1,
    TASKTAG_ARG2,
    TASKTAG_ARG3,
    TASKTAG_ARG4,
};

struct Task * NewCreateTaskTags(struct TagItem *tags);
struct MirrorTask* FindMirror(struct PrivatePPCBase* PowerPCBase, struct Task* task);
void commonRemTask(REGARG(struct Task* myTask, "a1"), REGARG(ULONG flag, "d0"), REGARG(struct ExecBase* SysBase, "a6"));

#define NewCreateTask(...)          \
    ({ struct TagItem tags[] = { __VA_ARGS__ }; struct Task *t = NewCreateTaskTags(tags); t; })

#endif /* _SUPPORT_H */
