#pragma pack(push,2)
#include <exec/types.h>
#include <exec/nodes.h>
#include <exec/lists.h>
#include <powerpc/powerpc.h>
#include <powerpc/powerpc_protos.h>
#pragma pack(pop)

#include "../support.h"
#include "../../src/powerpc.h"

#define DFUNC(x) x

void L_SignalPPC(struct PPCBase* PowerPCBase, struct TaskPPC* task, ULONG signals)
{
    struct PrivatePPCBase* privPowerPCBase = (struct PrivatePPCBase*)PowerPCBase;

    DFUNC(kprintf("[PPC] powerpc.library/SignalPPC(%08x, %08x)\n", task, signals));

    /*
     * EVERYTHING THAT IS NOT A PPC TASK GOES TO THE 68K SIDE, and this was
     * "case NT_TASK:" -- FIXES.md item 19 gap 1.
     *
     * With only NT_TASK and NT_PPCTASK handled and no default, a target of any
     * other type fell out of the switch and the signal was dropped in
     * SILENCE. NT_PROCESS is 13 (exec/nodes.h:56) and **most 68k programs are
     * Processes, not Tasks** -- anything started from the shell or Workbench
     * -- so SignalPPC to one of those did nothing at all.
     *
     * The original is structured as the negation and therefore has no such
     * hole: powerpc.p:10730 tests "ln_Type != NT_PPCTASK" and sends everything
     * else down one path. This reproduces that shape.
     *
     * A default cannot misroute a PPC task: both creation paths set
     * NT_PPCTASK, at functionsppc.c:360 and kernel.c:1241, so the only way to
     * reach here is a genuinely non-PPC node.
     *
     * WHAT IT DOES WITH IT IS OURS, NOT THE ORIGINAL'S, deliberately. The
     * original translates a 68k task to its PPC partner
     * (FindPPCCoreEntryM -> CORE_PROCPPC) and signals that, because the task
     * it is handed is expected to be a mirror. This library has no such
     * lookup yet -- that is item 19 gap 2, and pp_MirrorList already holds the
     * data for it -- so the signal is DELIVERED to the 68k task through
     * mySignal68K, which is what this switch already did for NT_TASK and is
     * the only sensible action for a 68k task that is not a mirror.
     */
    switch (task->tp_Task.tc_Node.ln_Type)
    {
        default:
        {
            Signal68K((struct Task*)task, signals);
            break;
        }
        case NT_PPCTASK:
        {
            if (privPowerPCBase->pp_ExceptionMode)
            {
                /*
                 * FROM AN EXCEPTION HANDLER, as WarpOS (powerpc.p:10744-10780):
                 * the task is not touched -- the pp_Mutex below and
                 * CheckExcSignal's wait would spin for ever in a handler that
                 * interrupted their holder. The signals go into the task's own
                 * tp_Link, queued on pp_TaskLinks for kernel.c's
                 * HandleDeferred, and a waiting task gets the decrementer soon,
                 * WarpOS's SetTimer(0). A second signal before the kernel has
                 * run is ORed in; WarpOS stores only the new one there
                 * (:10777-10779, "or r0,r0,r5" then "stw r5"), not copied. A
                 * task already being removed is not queued. FIXES.md "#1 PART B
                 * DESIGNED", 1 Nov 2026.
                 */
                if (task->tp_Task.tc_State != TS_REMOVED)
                {
                    struct TaskLink* link = &task->tp_Link;

                    if (!(link->tl_Used))
                    {
                        link->tl_Task = (APTR)task;
                        link->tl_Sig  = signals;
                        link->tl_Used = -1;
                        AddTailPPC((struct List*)&privPowerPCBase->pp_TaskLinks, (struct Node*)link);
                    }
                    else
                    {
                        link->tl_Sig |= signals;
                    }

                    if (task->tp_Task.tc_State == TS_WAIT)
                    {
                        setDEC(30);
                    }
                }
                return;
            }

            signals = CheckExcSignal(privPowerPCBase, task, signals);
            LockMutexPPC(&privPowerPCBase->pp_Mutex);

            task->tp_Task.tc_SigRecvd |= signals;

            switch (task->tp_Task.tc_State)
            {
                case TS_WAIT:
                {
                    if (task->tp_Task.tc_SigWait & signals)
                    {
                        RemovePPC((struct Node*)task);
                        task->tp_Task.tc_State = TS_READY;
                        InsertOnPri(privPowerPCBase, (struct List*)&privPowerPCBase->pp_ReadyTasks, task);
                        FreeMutexPPC(&privPowerPCBase->pp_Mutex);
                        struct TaskPPC* topTask = (struct TaskPPC*)privPowerPCBase->pp_ReadyTasks.mlh_Head;

                        if (topTask == task)
                        {
                            privPowerPCBase->pp_FlagReschedule = -1;
                            CauseDECInterrupt(privPowerPCBase);
                        }
                        return;
                    }
                    break;
                }
                case TS_CHANGING:
                {
                    task->tp_Task.tc_State = TS_RUN;
                    break;
                }
            }
            FreeMutexPPC(&privPowerPCBase->pp_Mutex);
        }
    }
    return;
}
