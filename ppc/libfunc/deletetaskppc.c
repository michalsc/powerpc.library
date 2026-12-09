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
#include <powerpc/portsPPC.h>
#include <powerpc/tasksPPC.h>
#pragma pack(pop)

#include "../libfunc.h"
#include "../support.h"
#include "../../src/powerpc.h"
#include "../../src/constants.h"

#define DFUNC(x) x

#define TASKPTR_AT      ((sizeof(struct PrivateTask) + 3) & ~3UL)

void L_DeleteTaskPPC(struct PrivatePPCBase* PowerPCBase, struct TaskPPC* PPCtask)
{
    DFUNC(kprintf("[PPC] powerpc.library/DeleteTaskPPC(%08x)\n", PPCtask));

    ULONG ownFlag = 0;

    struct TaskPPC* myTask = PowerPCBase->pp_ThisPPCProc;
    if ((!(PPCtask)) || (PPCtask == myTask))
    {
        ownFlag = 1;
        PPCtask = myTask;
    }

    /*
     * ONE TEARDOWN PER TASK (W3, REVIEW-LIB.md). Kryten (supportppc.c
     * SystemStart) deletes a crashed task its parent may already have
     * deleted: the second call returns here, before the snoops and ID_END
     * are done again. The flag is tested and set under
     * pp_SemTaskList, which every DeleteTaskPPC takes. The task list and
     * the count follow tp_TaskPtr below, which the first removal clears --
     * here, or in CommonExcError for a crashed task. 17.13b's Kryten never
     * calls DeleteTaskPPC (ppcfunctions.p:9905-9944); WarpOS has no Kryten.
     */
    L_ObtainSemaphorePPC(PowerPCBase, (struct SignalSemaphorePPC*)&PowerPCBase->pp_SemTaskList);
    ULONG wasDeleted = PPCtask->tp_Flags & TASKPPCF_DELETED;
    PPCtask->tp_Flags |= TASKPPCF_DELETED;
    L_ReleaseSemaphorePPC(PowerPCBase, (struct SignalSemaphorePPC*)&PowerPCBase->pp_SemTaskList);

    if (wasDeleted)
    {
        return;
    }

    L_ObtainSemaphorePPC(PowerPCBase, (struct SignalSemaphorePPC*)&PowerPCBase->pp_SemSnoopList);

    struct SnoopData* currSnoop = (struct SnoopData*)PowerPCBase->pp_Snoop.mlh_Head;
    struct SnoopData* nextSnoop;

    while ((nextSnoop = (struct SnoopData*)currSnoop->sd_Node.ln_Succ) != NULL)
    {
        if (currSnoop->sd_Type == SNOOP_EXIT)
        {
            CallSnoop(currSnoop->sd_Code, currSnoop->sd_Data, (ULONG)PPCtask, 0, 0, 0);
        }
        currSnoop = nextSnoop;
    }

    L_ReleaseSemaphorePPC(PowerPCBase, (struct SignalSemaphorePPC*)&PowerPCBase->pp_SemSnoopList);

    /*
     * THE TASK'S PORT IS NOT FREED HERE ANY MORE (T3, REVIEW-LIB.md). The two
     * FreeVec68K calls that were here are Run68K calls, and each waits for the
     * 68k's reply on this task's own port: the 68k frees the port, then sends
     * the ID_DNLL that HandleMsgs queues into it (kernel.c) and myWaitFor68K
     * reads back from it -- through freed memory. KillTask frees no port at
     * all, so a task killed by ID_END leaked it. Kryten frees it, with the
     * rest of the task's memory, once the task is off the CPU (supportppc.c
     * SystemStart). WarpOS frees it here, on its own heap, with no round trip
     * (powerpc.p:9489-9497); 17.13b frees it here with the same two waits
     * (ppcfunctions.p:6395-6411): THIS DIVERGES from both.
     */

    L_ObtainSemaphorePPC(PowerPCBase, (struct SignalSemaphorePPC*)&PowerPCBase->pp_SemTaskList);

    if (PPCtask->tp_TaskPtr)
    {
        L_RemovePPC(PowerPCBase, (struct Node*)PPCtask->tp_TaskPtr);
        PPCtask->tp_TaskPtr = NULL;                     //W3: removed and counted once
        PowerPCBase->pp_NumAllTasks -= 1;
    }

    L_ReleaseSemaphorePPC(PowerPCBase, (struct SignalSemaphorePPC*)&PowerPCBase->pp_SemTaskList);

    struct MsgPort* mirrorPort;
    struct NewTask* PPCNewtask = (struct NewTask*)PPCtask;

    if ((mirrorPort = PPCNewtask->nt_Task.pt_MirrorPort) != NULL)
    {
        struct MsgFrame* myFrame = CreateMsgFramePPC(PowerPCBase);
        myFrame->mf_Identifier = ID_END;
        myFrame->mf_MirrorPort = mirrorPort;
        SendMsgFramePPC(PowerPCBase, myFrame);
    }

    if (ownFlag)
    {
        PPCtask->tp_Task.tc_State = TS_REMOVED;
        PowerPCBase->pp_FlagReschedule = -1;
        CauseDECInterrupt(PowerPCBase);
        TaskHalt();
    }
    else if (!(PPCtask->tp_Flags & (TASKPPCF_CRASHED)))
    {
        /*
         * ITS TIMER NODE COMES OFF pp_WaitTime FIRST (T2, REVIEW-LIB.md). A
         * task deleted inside WaitTime left its node -- a local on its own
         * stack (myWaitTime) -- on pp_WaitTime. At the deadline the kernel's
         * sweep (kernel.c TaskCheck) marked the deleted task TS_READY and
         * unlinked the node; once Kryten had freed the stack, it walked and
         * wrote freed memory instead.
         * The node is found by wt_Task and taken off as WaitTime handles
         * the list: pp_SemWaitList against another WaitTime's AddHead,
         * pp_Mutex against its removal after WaitPPC, and pp_FlagWait raised
         * so the sweep skips the list (it runs only with pp_Mutex free,
         * kernel.c:310 and :392, but WaitTime raises it there too).
         * DIVERGES from WarpOS, which has the same gap: the node is on the
         * stack (powerpc.p:11740-11741) and this path only moves the task
         * (:9523-9531). 17.13b the same (ppcfunctions.p:9267-9270, :6463-6484).
         * NOT DONE: the SemWait node of a task deleted while it waits for a
         * semaphore (myObtainSemaphorePPC, a stack local) stays on that
         * semaphore's queue -- the same class, REVIEW-LIB.md T2.
         */
        L_ObtainSemaphorePPC(PowerPCBase, (struct SignalSemaphorePPC*)&PowerPCBase->pp_SemWaitList);
        LockMutexPPC(&PowerPCBase->pp_Mutex);
        PowerPCBase->pp_FlagWait++;

        struct WaitTime* currWait = (struct WaitTime*)PowerPCBase->pp_WaitTime.mlh_Head;
        struct WaitTime* nxtWait;

        while ((nxtWait = (struct WaitTime*)currWait->wt_Node.ln_Succ) != NULL)
        {
            if (currWait->wt_Task == PPCtask)
            {
                L_RemovePPC(PowerPCBase, (struct Node*)currWait);
            }
            currWait = nxtWait;
        }

        PowerPCBase->pp_FlagWait--;
        L_RemovePPC(PowerPCBase, (struct Node*)PPCtask);
        L_AddTailPPC(PowerPCBase, (struct List*)&PowerPCBase->pp_RemovedTasks, (struct Node*)PPCtask);
        PPCtask->tp_Task.tc_State = TS_REMOVED;
        FreeMutexPPC(&PowerPCBase->pp_Mutex);
        L_ReleaseSemaphorePPC(PowerPCBase, (struct SignalSemaphorePPC*)&PowerPCBase->pp_SemWaitList);
    }
    return;
}
