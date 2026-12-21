// Copyright (c) 2019-2021, 2024, 2026 Dennis van der Boon
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.

#pragma pack(push,2)
#include <exec/types.h>
#include <exec/nodes.h>
#include <exec/lists.h>
#include <exec/memory.h>
#include <powerpc/powerpc.h>
#include <powerpc/tasksPPC.h>
#include <powerpc/portsPPC.h>
#pragma pack(pop)

#include "../libfunc.h"
#include "../support.h"
#include "../../src/powerpc.h"
#include "../../src/libstructs.h"

/*
    Kryten: the PPC system task that frees removed tasks. A task that ended or
    crashed is put on pp_RemovedTasks by the scheduler (SwitchPPC) once it is off
    the CPU; this task wakes up every few seconds and releases what such a task
    still holds: its pools, its memory list, its message port (for tasks created
    on the PPC), the task structure with its stack, and it replies the task's
    death notice (TASKATTR_NOTIFYMSG). A crashed task created on the PPC is
    deleted properly first, which also ends its 68k mirror.

    pp_RemovedTasks is changed by the kernel in exception context; RemHeadPPC
    runs in the no-switch section, so the kernel never touches the list while
    this task is inside it.
*/
void L_SystemStart(struct PrivatePPCBase* PowerPCBase)
{
    struct TaskPPC* myTask;
    APTR myPool;
    struct MemList* myMem;
    struct Message* myNotice;

    D(kprintf("[PPC] Kryten up\n"));

    while (1)
    {
        L_WaitTime(PowerPCBase, 0, 0x4c0000);       /* around 5 seconds */

        while ((myTask = (struct TaskPPC*)L_RemHeadPPC(PowerPCBase, (struct List*)&PowerPCBase->pp_RemovedTasks)) != NULL)
        {
            D(kprintf("[PPC] Kryten: freeing task %08x\n", myTask));

            /* A signal queued for the kernel through the task's own link must be delivered first */
            while (*((volatile UWORD*)&myTask->tp_Link.tl_Used))
            {
                CauseDECInterrupt(PowerPCBase);
            }

            if ((myTask->tp_Flags & TASKPPCF_CRASHED) && (myTask->tp_Flags & TASKPPCF_CREATORPPC))
            {
                L_DeleteTaskPPC(PowerPCBase, myTask);
            }

            while ((myPool = (APTR)L_RemHeadPPC(PowerPCBase, (struct List*)&myTask->tp_TaskPools)) != NULL)
            {
                L_DeletePoolPPC(PowerPCBase, myPool);
            }

            while ((myMem = (struct MemList*)L_RemHeadPPC(PowerPCBase, (struct List*)&myTask->tp_Task.tc_MemEntry)) != NULL)
            {
                FreeVec68K(PowerPCBase, myMem->ml_ME[0].me_Un.meu_Addr);
                FreeVec68K(PowerPCBase, myMem);
            }

            if ((myTask->tp_Flags & TASKPPCF_CREATORPPC) && (myTask->tp_Msgport))
            {
                FreeVec68K(PowerPCBase, myTask->tp_Msgport->mp_Semaphore.ssppc_reserved);
                FreeVec68K(PowerPCBase, myTask->tp_Msgport);
            }

            if (((myNotice = myTask->tp_MessageRIP) != NULL) && (myNotice->mn_ReplyPort))
            {
                L_PutMsgPPC(PowerPCBase, (struct MsgPortPPC*)myNotice->mn_ReplyPort, myNotice);
            }

            (kprintf("Calling FreeVec68K\n"));
            FreeVec68K(PowerPCBase, myTask);
            (kprintf("FreeVec68K returned\n"));
        }
    }
}
