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

#include "support.h"
#include <stdarg.h>
#include <stdint.h>

#include <proto/exec.h>
#include <proto/utility.h>
#include <clib/alib_protos.h>
#include <stddef.h>

#include "powerpc.h"
#include "powerpc_private.h"
#include "constants.h"

__attribute__((optimize("no-tree-loop-distribute-patterns")))
size_t strlen(const char * str)
{
    int len = 0;

    while (*str++) len++;

    return len;
}

void commonRemTask(REGARG(struct Task* myTask, "a1"), REGARG(ULONG flag, "d0"), REGARG(struct ExecBase* SysBase, "a6"))
{
    if (!(myTask))
    {
        myTask = SysBase->ThisTask;
    }

    if (myTask->tc_Node.ln_Type == NT_PROCESS)
    {
        struct PrivatePPCBase* PowerPCBase = *(struct PrivatePPCBase**)GLOBAL_PPCBASE;
        struct MirrorTask* currMir;
        struct MirrorTask* nxtMir;
        struct MirrorTask* found = NULL;

        /*
         * M7: THE ENTRY IS FOUND AND TAKEN OFF IN ONE FORBID SECTION, and what
         * needs the 68k's time comes after it -- the END frame (CreateMsgFrame
         * can wait for the PPC to free a frame, Q4), DeleteMsgPort and FreeVec. A
         * second remover of the same task (the owner exiting while another
         * process kills it) finds nothing, where it used to find the entry still
         * listed while this one was waiting for a frame, and freed it twice.
         * 17.13b sends the END frame first and removes after it (powerpc.s:3130-3140);
         * the entry is off the list before the PPC task is told now.
         */
        Forbid();

        currMir = (struct MirrorTask*)PowerPCBase->pp_MirrorList.mlh_Head;

        while (nxtMir = (struct MirrorTask*)currMir->mt_Node.mln_Succ)
        {
            if (currMir->mt_Task == myTask)
            {
                Remove((struct Node*)currMir);
                found = currMir;
                break;
            }
            currMir = nxtMir;
        }

        Permit();

        if (found)
        {
            /*
             * ONLY A PPC TASK THAT EXISTS IS ENDED -- M3 (REVIEW-LIB.md). An
             * entry whose first call never came back has no PPC task, and
             * HandleMsgs (kernel.c) routes ID_END through mf_PPCTask: NULL
             * was dereferenced there. NO COUNTERPART in WarpOS, whose entry
             * always holds its PPC process (CreatePPCProc runs before
             * CreateCoreEntry, powerpc.s:3754-3755, :3816) and whose RemTask
             * patch signals it (:5039-5041).
             */
            if ((!(flag)) && (found->mt_PPCTask))
            {
                struct MsgFrame* myFrame = CreateMsgFrame(PowerPCBase);
                myFrame->mf_Identifier = ID_END;
                myFrame->mf_PPCTask = found->mt_PPCTask;
                SendMsgFrame(PowerPCBase, myFrame);
            }
            /*
                The mirror port belongs to myTask. DeleteMsgPort frees mp_SigBit in
                the CALLER's tc_SigAlloc, which is wrong when another task removes
                myTask (RemTask(other)): that task would lose a signal it may be
                using. FreeSignal(-1) is a no-op.
            */
            if (myTask != SysBase->ThisTask)
            {
                found->mt_Port->mp_SigBit = -1;
            }
            /*
                Frames the PPC side sent before the entry came off the list are
                still queued; the interrupt drops any later ones (MirrorPortAlive).
                Give the queued ones back instead of losing them with the port.
            */
            {
                struct Message* msg;
                while ((msg = GetMsg(found->mt_Port)) != NULL)
                {
                    FreeMsgFrame(PowerPCBase, (struct MsgFrame*)msg);
                }
            }
            DeleteMsgPort(found->mt_Port);
            FreeVec(found);
        }
    }
    return;
}

struct MirrorTask* FindMirror(struct PrivatePPCBase* PowerPCBase, struct Task* task)
{
    struct ExecBase* SysBase = PowerPCBase->pp_Public.PPC_SysLib;
    struct MirrorTask* found = NULL;
    struct MirrorTask* currMir;
    struct MirrorTask* nxtMir;

    Forbid();

    currMir = (struct MirrorTask*)PowerPCBase->pp_MirrorList.mlh_Head;

    while (nxtMir = (struct MirrorTask*)currMir->mt_Node.mln_Succ)
    {
        if (currMir->mt_Task == task)
        {
            found = currMir;
            break;
        }
        currMir = nxtMir;
    }

    Permit();

    return found;
}

struct Task * NewCreateTaskTags(struct TagItem *tags)
{
    struct ExecBase *SysBase = *(struct ExecBase **)4;
    struct Library *UtilityBase = OpenLibrary("utility.library", 0);
    struct Task *task = NULL;

    APTR entry = (APTR)GetTagData(TASKTAG_PC, 0, tags);
    APTR task_name = (APTR)GetTagData(TASKTAG_NAME, (ULONG)"task", tags);
    APTR userdata = (APTR)GetTagData(TASKTAG_USERDATA, 0, tags);
    ULONG task_name_len = strlen(task_name) + 1;
    UBYTE priority = GetTagData(TASKTAG_PRI, 0, tags);
    ULONG stacksize = GetTagData(TASKTAG_STACKSIZE, 8192, tags);
    ULONG args[] = {
        GetTagData(TASKTAG_ARG1, 0, tags),
        GetTagData(TASKTAG_ARG2, 0, tags),
        GetTagData(TASKTAG_ARG3, 0, tags),
        GetTagData(TASKTAG_ARG4, 0, tags)
    };
    ULONG argcnt = 0;

    if (FindTagItem(TASKTAG_ARG4, tags)) {
        argcnt = 4;
    }
    else if (FindTagItem(TASKTAG_ARG3, tags)) {
        argcnt = 3;
    }
    else if (FindTagItem(TASKTAG_ARG2, tags)) {
        argcnt = 2;
    }
    else if (FindTagItem(TASKTAG_ARG1, tags)) {
        argcnt = 1;
    }

    if (entry != NULL)
    {
        task = AllocMem(sizeof(struct Task), MEMF_PUBLIC | MEMF_CLEAR);
        struct MemList *ml = AllocMem(sizeof(struct MemList) + 2*sizeof(struct MemEntry), MEMF_PUBLIC | MEMF_CLEAR);
        ULONG *stack = AllocMem(stacksize, MEMF_PUBLIC | MEMF_CLEAR);
        ULONG *sp = (ULONG *)((ULONG)stack + stacksize);
        STRPTR name_copy = AllocMem(task_name_len, MEMF_PUBLIC | MEMF_CLEAR);
        
        CopyMem((APTR)task_name, name_copy, task_name_len);

        ml->ml_NumEntries = 3;
        ml->ml_ME[0].me_Un.meu_Addr = task;
        ml->ml_ME[0].me_Length = sizeof(struct Task);

        ml->ml_ME[1].me_Un.meu_Addr = stack;
        ml->ml_ME[1].me_Length = stacksize;

        ml->ml_ME[2].me_Un.meu_Addr = name_copy;
        ml->ml_ME[2].me_Length = task_name_len;

        sp -= argcnt;

        for (int i=0; i < argcnt; i++) {
            sp[i] = args[i];
        }

        task->tc_UserData = userdata;
        task->tc_SPLower = stack;
        task->tc_SPUpper = (APTR)((ULONG)stack + stacksize);
        task->tc_SPReg = sp;

        task->tc_Node.ln_Name = name_copy;
        task->tc_Node.ln_Type = NT_TASK;
        task->tc_Node.ln_Pri = priority;

        NewList(&task->tc_MemEntry);
        AddHead(&task->tc_MemEntry, &ml->ml_Node);

        AddTask(task, entry, NULL);
    }
    
    CloseLibrary(UtilityBase);

    return task;
}
