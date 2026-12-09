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
#include <powerpc/powerpc.h>
#include <powerpc/semaphoresPPC.h>
#pragma pack(pop)

#include <stddef.h>

#include "../libfunc.h"
#include "../support.h"
#include "../../src/constants.h"

#define DFUNC(x) x

void L_ReleaseSemaphorePPC(struct PrivatePPCBase* PowerPCBase, struct SignalSemaphorePPC* SemaphorePPC)
{
    DFUNC(kprintf("[PPC] powerpc.library/ReleaseSemaphorePPC(%08x)\n", SemaphorePPC));

    LockMutexPPC(&PowerPCBase->pp_Mutex);

    SemaphorePPC->ssppc_SS.ss_NestCount -= 1;

    if (SemaphorePPC->ssppc_SS.ss_NestCount < 0)
    {
        FreeMutexPPC(&PowerPCBase->pp_Mutex);
        HaltError(ERR_ESEM);
    }

    if (SemaphorePPC->ssppc_SS.ss_NestCount > 0)
    {
        SemaphorePPC->ssppc_SS.ss_QueueCount -= 1;
        FreeMutexPPC(&PowerPCBase->pp_Mutex);
    }
    else
    {
        /*
         * THE HAND-OFF IS DECIDED WHILE pp_Mutex IS HELD -- R1, a deliberate
         * divergence from WarpOS and 17.13b (FIXES.md "CODE REVIEW OF lib/").
         * Both free their lock before the hand-off writes the new owner --
         * PERMIT at powerpc.p:10079, the owner at :10097; AtomicDone in
         * 17.13b's .NotLast -- and both ObtainSemaphoreSharedPPCs grant at
         * once when the owner is 0 (powerpc.p:13756-13760). A task switch in
         * that window gave a shared caller the semaphore while an exclusive
         * waiter was being made its owner: two holders. Here every grant --
         * the waiters taken off the queue, the owner, the nest count -- is
         * made before pp_Mutex is freed, and only the wake-ups come after,
         * because SignalPPC and ReplyMsgPPC take pp_Mutex themselves.
         *
         * Who is woken: an exclusive task by its pointer, wakeTask -- its
         * wait node is not written; nothing reads it after the grant (until
         * T4, a granted TrySemaphorePPC waiter whose time ran out took that
         * node off the queue a second time) -- and
         * everything else, shared waiters and messages, chained through
         * their own nodes, which nobody reads after the wake-up. Each link
         * is read before its node is woken (R5). The grants, the order of
         * the wake-ups and the walks are the ones the code made before.
         */
        struct TaskPPC* wakeTask = NULL;
        struct SemWait* wakeHead = NULL;
        struct SemWait* wakeTail = NULL;
        ULONG           handOff  = 0;

#define SEMWAKE(w)  { (w)->sw_Node.mln_Succ = NULL;                                  \
                      if (wakeTail) wakeTail->sw_Node.mln_Succ = (struct MinNode*)(w); \
                      else wakeHead = (w);                                           \
                      wakeTail = (w); }

        SemaphorePPC->ssppc_SS.ss_Owner = 0;
        SemaphorePPC->ssppc_SS.ss_QueueCount -= 1;

        if (SemaphorePPC->ssppc_SS.ss_QueueCount != -1)
        {
            handOff = 1;
            SemaphorePPC->ssppc_lock = 1;   //WarpOS's flag for TrySemaphorePPC (powerpc.p:10078, :10185), kept; since T4 TrySemaphorePPC reads ss_Owner and nothing in lib/ reads the flag
            struct SemWait* myWait = (struct SemWait*)L_RemHeadPPC(PowerPCBase, (struct List*)&SemaphorePPC->ssppc_SS.ss_WaitQueue);

            if (myWait)
            {
                struct TaskPPC* currTask = myWait->sw_Task;
                struct TaskPPC* sigTask = (struct TaskPPC*)((ULONG)currTask & ~SM_SHARED);
                if (!(SM_SHARED & (ULONG)currTask)) //not shared
                {
                    if (sigTask)
                    {
                        SemaphorePPC->ssppc_SS.ss_Owner = (struct Task*)sigTask;
                        SemaphorePPC->ssppc_SS.ss_NestCount += 1;
                        wakeTask = sigTask;
                    }
                    else
                    {
                        SemaphorePPC->ssppc_SS.ss_Owner = (struct Task*)myWait->sw_Semaphore;
                        myWait->sw_Semaphore = SemaphorePPC;
                        SemaphorePPC->ssppc_SS.ss_NestCount += 1;
                        SEMWAKE(myWait);

                        myWait = (struct SemWait*)SemaphorePPC->ssppc_SS.ss_WaitQueue.mlh_Head;
                        struct SemWait* nxtWait;

                        while ((nxtWait = (struct SemWait*)myWait->sw_Node.mln_Succ))
                        {
                            if (!(myWait->sw_Task))
                            {
                                if (!(myWait->sw_Semaphore))
                                {
                                    struct MinNode* predWait = myWait->sw_Node.mln_Pred;
                                    predWait->mln_Succ = (struct MinNode*)nxtWait;
                                    nxtWait->sw_Node.mln_Pred = predWait;

                                    SemaphorePPC->ssppc_SS.ss_NestCount += 2;
                                    myWait->sw_Semaphore = SemaphorePPC;
                                    SEMWAKE(myWait);
                                }
                            }
                            else if (myWait->sw_Task == (struct TaskPPC*)SemaphorePPC->ssppc_SS.ss_Owner)
                            {
                                struct MinNode* predWait = myWait->sw_Node.mln_Pred;
                                predWait->mln_Succ = (struct MinNode*)nxtWait;
                                nxtWait->sw_Node.mln_Pred = predWait;

                                SemaphorePPC->ssppc_SS.ss_NestCount += 1;
                                wakeTask = myWait->sw_Task;
                                break;
                            }
                            myWait = nxtWait;
                        }
                    }
                }
                else //shared
                {
                    //the walk starts at the queue's head, read now, as WarpOS .wakeshared (powerpc.p:10152): R5
                    struct SemWait* nxtWait = (struct SemWait*)SemaphorePPC->ssppc_SS.ss_WaitQueue.mlh_Head;

                    while (myWait)
                    {
                        SemaphorePPC->ssppc_SS.ss_NestCount += 1;
                        if (!((ULONG)myWait->sw_Task & ~SM_SHARED))     //a message: granted and its waiter word cleared
                        {
                            myWait->sw_Semaphore = SemaphorePPC;
                            myWait->sw_Task = 0;
                        }
                        SEMWAKE(myWait);

                        myWait = NULL;
                        while (nxtWait)
                        {
                            struct SemWait* candWait = nxtWait;
                            nxtWait = (struct SemWait*)candWait->sw_Node.mln_Succ;
                            //no successor: the list's tail marker, whose "sw_Task" is ss_MultipleLink -- stop, as 17.13b's .link31 (FIXES.md "CODE REVIEW OF lib/", #2)
                            if (!(nxtWait))
                            {
                                break;
                            }
                            if ((ULONG)candWait->sw_Task & SM_SHARED)
                            {
                                L_RemovePPC(PowerPCBase, (struct Node*)candWait);
                                myWait = candWait;
                                break;
                            }
                        }
                    }
                }
            }
        }
#undef SEMWAKE

        FreeMutexPPC(&PowerPCBase->pp_Mutex);

        //the wake-ups, after the lock; each link read before its node is woken (R5)
        while (wakeHead)
        {
            struct SemWait* doneWait = wakeHead;
            struct TaskPPC* doneTask = (struct TaskPPC*)((ULONG)doneWait->sw_Task & ~SM_SHARED);
            wakeHead = (struct SemWait*)doneWait->sw_Node.mln_Succ;

            if (doneTask)
            {
                L_SignalPPC(PowerPCBase, doneTask, SIGF_SINGLE);
            }
            else
            {
                L_ReplyMsgPPC(PowerPCBase, (struct Message*)doneWait);
            }
        }
        if (wakeTask)
        {
            L_SignalPPC(PowerPCBase, wakeTask, SIGF_SINGLE);
        }
        if (handOff)
        {
            SemaphorePPC->ssppc_lock = 0;
        }
    }
    return;
}
