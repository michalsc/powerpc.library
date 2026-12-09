/*
    Copyright © 2026 Michal Schulz <michal.schulz@gmx.de>
    https://github.com/michalsc

    This Source Code Form is subject to the terms of the
    Mozilla Public License, v. 2.0. If a copy of the MPL was not distributed
    with this file, You can obtain one at http://mozilla.org/MPL/2.0/.
*/

#ifndef _KERNEL_H
#define _KERNEL_H

#include "../src/powerpc.h"
#include "../src/libstructs.h"
#include "support.h"

void PatchLVOTable(struct PPCBase *ppcbase);

ULONG KSystemCall(struct PrivatePPCBase * PowerPCBase, struct SysCall *sc);
struct MsgFrame* KCreateMsgFramePPC(struct PrivatePPCBase *PowerPCBase);
struct MsgFrame* KGetMsgFramePPC(struct PrivatePPCBase* PowerPCBase);
void KFreeMsgFramePPC(struct PrivatePPCBase* PowerPCBase, struct MsgFrame* msgFrame);
void KSendMsgFramePPC(struct PrivatePPCBase* PowerPCBase, struct MsgFrame* msgFrame);

static inline ULONG CallKernel(struct PrivatePPCBase* PowerPCBase, struct SysCall *sc) {
    if (PowerPCBase->pp_ExceptionMode) {
        return KSystemCall(PowerPCBase, sc);
    } else {
        return SystemCall(sc);
    }
}

#endif /* _KERNEL_H */
