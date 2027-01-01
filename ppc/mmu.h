/*
    Copyright © 2027 Michal Schulz <michal.schulz@gmx.de>
    https://github.com/michalsc

    This Source Code Form is subject to the terms of the
    Mozilla Public License, v. 2.0. If a copy of the MPL was not distributed
    with this file, You can obtain one at http://mozilla.org/MPL/2.0/.
*/

#ifndef _PPC_MMU_H
#define _PPC_MMU_H

#include <exec/types.h>
#include "../src/config.h"

struct PrivatePPCBase;
struct iframe;
struct XBoot;

#if HAVE_MMU

/* BATs, page table and segment registers; turns translation on. Before the first exception. */
void MMUInit(struct PrivatePPCBase *PowerPCBase, ULONG htab, ULONG test);

/* Boot time tests, EE off, no task running. Needs a working exception path. */
void MMUTest(struct PrivatePPCBase *PowerPCBase);

/*
    DSI from Exception_Entry, before anything else is done there. TRUE if handled: the
    page was mapped, or the boot tests expected the fault. FALSE: report it as usual.
*/
BOOL MMUDataFault(struct PrivatePPCBase *PowerPCBase, struct iframe *iframe);

/* ISI from Exception_Entry, the same way as MMUDataFault */
BOOL MMUInstFault(struct PrivatePPCBase *PowerPCBase, struct iframe *iframe);

struct TaskPPC;

/* Per task MMU state (BAT0-3, segment registers, SDR1) in the frame: see ppc/mmu.c */
void MMUInitFrame(struct PrivatePPCBase *PowerPCBase, struct iframe *iframe);
void MMUSaveState(struct PrivatePPCBase *PowerPCBase, struct iframe *iframe);
void MMURestoreState(struct PrivatePPCBase *PowerPCBase, struct iframe *iframe, struct TaskPPC *task);

#endif

#endif /* _PPC_MMU_H */
