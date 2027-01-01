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
#include "../mmu.h"

#define TASKPTR_AT      ((sizeof(struct PrivateTask) + 3) & ~3UL)

struct TaskPPC* L_CreateTaskPPC(struct PrivatePPCBase* PowerPCBase, struct TagItem* taglist)
{
    DFUNC(kprintf("[PPC] powerpc.library/CreateTaskPPC(%08x)\n", taglist));

    ULONG value, memStack, myCode;
    LONG longvalue;
    APTR memName;

    struct TaskPPC* newTask;
    struct MemList* memNameml;
    struct MemList* memStackml;
    struct MemList* memFrameml;

    struct iframe* memFrame;
    struct MsgPortPPC* memPort;
    struct TaskPtr* taskPtr;

    struct TaskPPC* currTask = PowerPCBase->pp_ThisPPCProc;
    currTask->tp_Flags |= TASKPPCF_CHOWN;

    if ((myCode = L_GetTagDataPPC(PowerPCBase, TASKATTR_CODE, 0, taglist)) != 0)
    {
        if ((newTask = AllocVec68K(PowerPCBase, TASKPTR_AT + sizeof(struct TaskPtr), MEMF_PUBLIC | MEMF_CLEAR)) != NULL)
        {
            newTask->tp_Link.tl_Task = newTask;
            newTask->tp_Link.tl_Sig = 0xfff;
            L_NewListPPC(PowerPCBase, (struct List*)&newTask->tp_Task.tc_MemEntry);
            newTask->tp_Task.tc_Node.ln_Type = NT_PPCTASK;
            newTask->tp_Task.tc_Flags = TF_PROCTIME;
            newTask->tp_PowerPCBase = PowerPCBase;

            if ((value = L_GetTagDataPPC(PowerPCBase, TASKATTR_NAME, 0, taglist)) != 0)
            {
                ULONG nameSize = strlen((const char*)value) + 1;
                if ((memName = AllocVec68K(PowerPCBase, nameSize, MEMF_PUBLIC | MEMF_CLEAR)) != NULL)
                {
                    if ((memNameml = AllocVec68K(PowerPCBase, sizeof(struct MemList), MEMF_PUBLIC | MEMF_CLEAR)) != NULL)
                    {
                        memNameml->ml_NumEntries = 1;
                        memNameml->ml_ME[0].me_Un.meu_Addr = memName;
                        memNameml->ml_ME[0].me_Length = nameSize;
                        L_AddHeadPPC(PowerPCBase, (struct List*)&newTask->tp_Task.tc_MemEntry, (struct Node*)memNameml);
                        CopyStr((APTR)value, (APTR)memName);
                        newTask->tp_Task.tc_Node.ln_Name = memName;

                        if ((value = L_GetTagDataPPC(PowerPCBase, TASKATTR_SYSTEM, 0, taglist)) != 0)
                        {
                            newTask->tp_Flags = TASKPPCF_SYSTEM;
                        }

                        if ((value = L_GetTagDataPPC(PowerPCBase, TASKATTR_ATOMIC, 0, taglist)) != 0)
                        {
                            newTask->tp_Flags |= TASKPPCF_ATOMIC;
                        }

                        L_NewListPPC(PowerPCBase, (struct List*)&newTask->tp_TaskPools);

                        newTask->tp_Task.tc_Node.ln_Pri = L_GetTagDataPPC(PowerPCBase, TASKATTR_PRI, 0, taglist);

                        longvalue = (LONG)L_GetTagDataPPC(PowerPCBase, TASKATTR_NICE, 0, taglist);

                        if (longvalue < -20)
                        {
                            longvalue = -20;
                        }
                        else if (longvalue > 20)
                        {
                            longvalue = 20;
                        }

                        newTask->tp_Nice = longvalue;

                        if ((value = L_GetTagDataPPC(PowerPCBase, TASKATTR_MOTHERPRI, 0, taglist)) != 0)
                        {
                            newTask->tp_Task.tc_Node.ln_Pri = currTask->tp_Task.tc_Node.ln_Pri;
                            newTask->tp_Nice = currTask->tp_Nice;
                        }

                        value = L_GetTagDataPPC(PowerPCBase, TASKATTR_STACKSIZE, 0x10000, taglist);

                        if (value < 0x10000)
                        {
                            value = 0x10000;
                        }

                        newTask->tp_StackSize = value;

                        if ((memStack = (ULONG)AllocVec68K(PowerPCBase, value, MEMF_PUBLIC | MEMF_CLEAR)) != 0)
                        {
                            ULONG SPointer = memStack + value;
                            newTask->tp_Task.tc_SPLower = (APTR)memStack;
                            newTask->tp_Task.tc_SPUpper = (APTR)SPointer;
                            SPointer = (SPointer - 56) & -32;
                            newTask->tp_Task.tc_SPReg = (APTR)SPointer;
                            newTask->tp_StackMem = (APTR)memStack;

                            if ((memStackml = AllocVec68K(PowerPCBase, sizeof(struct MemList), MEMF_PUBLIC | MEMF_CLEAR)) != NULL)
                            {
                                memStackml->ml_NumEntries = 1;
                                memStackml->ml_ME[0].me_Un.meu_Addr = (APTR)memStack;
                                memStackml->ml_ME[0].me_Length = value;
                                L_AddHeadPPC(PowerPCBase, (struct List*)&newTask->tp_Task.tc_MemEntry, (struct Node*)memStackml);

                                if ((memFrame = AllocVec68K(PowerPCBase, sizeof(struct iframe), MEMF_PUBLIC | MEMF_CLEAR)) != NULL)
                                {
                                    newTask->tp_ContextMem = memFrame;
                                    memFrame->if_Context.ec_GPR[1] = SPointer;
                                    if ((memFrameml = AllocVec68K(PowerPCBase, sizeof(struct MemList), MEMF_PUBLIC | MEMF_CLEAR)) != NULL)
                                    {
                                        memFrameml->ml_NumEntries = 1;
                                        memFrameml->ml_ME[0].me_Un.meu_Addr = (APTR)memFrame;
                                        memFrameml->ml_ME[0].me_Length = sizeof(struct iframe);
                                        L_AddHeadPPC(PowerPCBase, (struct List*)&newTask->tp_Task.tc_MemEntry, (struct Node*)memFrameml);

                                        memFrame->if_Context.ec_UPC.ec_SRR0 = myCode;
                                        memFrame->if_Context.ec_SRR1 = MACHINESTATE_DEFAULT | PowerPCBase->pp_MMUMsr;
#if HAVE_MMU
                                        MMUInitFrame(PowerPCBase, memFrame);
#endif
                                        memFrame->if_Context.ec_GPR[2] = getR2();

                                        /*
                                            * TASKATTR_BAT: THE FLAG, AND EVERY TASK'S BATs. WarpOS gives
                                            * such a task PPC_BAT and sets TASKPPCF_BAT (powerpc.p:9130-9143),
                                            * but PPC_BAT maps the Amiga space with EA == PA
                                            * (powerpc.p:529-578), which no PCI card has, and this library
                                            * has no BAT mode (ChangeMMU is a stub, as in 17.13b). This used
                                            * to copy pp_StoredBATs, which nothing fills: the task started
                                            * with all four BATs zero ("Not working"). 17.13b set the flag
                                            * and copied an array nothing filled either
                                            * (ppcfunctions.p:4977-5004), so its tasks all ran alike. Now
                                            * the flag is set as in both originals and the BATs are the
                                            * system ones every task gets. FIXES.md "ITEM 14C", 31 Oct 2026.
                                            */
                                        if ((value = L_GetTagDataPPC(PowerPCBase, TASKATTR_BAT, 0, taglist)) != 0)
                                        {
                                            newTask->tp_Flags |= TASKPPCF_BAT;
                                        }

                                        value = *((ULONG*)((ULONG)PowerPCBase + _LVOEndTask + 2));

                                        memFrame->if_Context.ec_LR = L_GetTagDataPPC(PowerPCBase, TASKATTR_EXITCODE, value, taglist);

                                        if ((value = L_GetTagDataPPC(PowerPCBase, TASKATTR_PRIVATE, 0, taglist)) != 0)
                                        {
                                            memFrame->if_Context.ec_GPR[13] = value | 1;
                                        }
                                        else
                                        {
                                            memFrame->if_Context.ec_GPR[13] = (ULONG)PowerPCBase->pp_ThisPPCProc;
                                        }

                                        if ((value = L_GetTagDataPPC(PowerPCBase, TASKATTR_INHERITR2, 0, taglist)) != 0)
                                        {
                                            memFrame->if_Context.ec_GPR[2] = getR2();
                                        }
                                        else
                                        {
                                            memFrame->if_Context.ec_GPR[2] = L_GetTagDataPPC(PowerPCBase, TASKATTR_R2, 0, taglist);
                                        }

                                        memFrame->if_Context.ec_GPR[3] = L_GetTagDataPPC(PowerPCBase, TASKATTR_R3, 0, taglist);
                                        memFrame->if_Context.ec_GPR[4] = L_GetTagDataPPC(PowerPCBase, TASKATTR_R4, 0, taglist);
                                        memFrame->if_Context.ec_GPR[5] = L_GetTagDataPPC(PowerPCBase, TASKATTR_R5, 0, taglist);
                                        memFrame->if_Context.ec_GPR[6] = L_GetTagDataPPC(PowerPCBase, TASKATTR_R6, 0, taglist);
                                        memFrame->if_Context.ec_GPR[7] = L_GetTagDataPPC(PowerPCBase, TASKATTR_R7, 0, taglist);
                                        memFrame->if_Context.ec_GPR[8] = L_GetTagDataPPC(PowerPCBase, TASKATTR_R8, 0, taglist);
                                        memFrame->if_Context.ec_GPR[9] = L_GetTagDataPPC(PowerPCBase, TASKATTR_R9, 0, taglist);
                                        memFrame->if_Context.ec_GPR[10] = L_GetTagDataPPC(PowerPCBase, TASKATTR_R10, 0, taglist);

                                        if ((memPort = AllocVec68K(PowerPCBase, sizeof(struct MsgPortPPC), MEMF_PUBLIC | MEMF_CLEAR)) != NULL)
                                        {
                                            L_NewListPPC(PowerPCBase, (struct List*)&memPort->mp_IntMsg);
                                            L_NewListPPC(PowerPCBase, (struct List*)&memPort->mp_Port.mp_MsgList);

                                            newTask->tp_Task.tc_SigAlloc = SYS_SIGALLOC;

                                            memPort->mp_Port.mp_SigBit = SIGB_DOS;

                                            if (L_InitSemaphorePPC(PowerPCBase, &memPort->mp_Semaphore) == -1)
                                            {
                                                memPort->mp_Port.mp_SigTask = newTask;
                                                memPort->mp_Port.mp_Flags = PA_SIGNAL;
                                                memPort->mp_Port.mp_Node.ln_Type = NT_MSGPORTPPC;
                                                newTask->tp_Msgport = memPort;

                                                /*
                                                    * W4 (REVIEW-LIB.md): THE NOTICE. TASKATTR_NOTIFYMSG is a message the
                                                    * application supplies; once the child is removed from the system it is sent
                                                    * to the message's reply port (WarpOS History.txt, 23.8.2000). WarpOS keeps it
                                                    * in tp_MessageRIP (powerpc.p:9263-9267) and its reaper sends it
                                                    * (powerpc.p:3724-3732); here Kryten does (supportppc.c SystemStart).
                                                    * 17.13b and 17.15 stored it in tp_PoolMem, which nothing read, and put a
                                                    * 928-byte block that nothing read either in tp_MessageRIP
                                                    * (ppcfunctions.p:5184-5202, whose own comment says it was never
                                                    * implemented). That block is no longer allocated, and with it goes the
                                                    * free of tp_MessageRIP on the failure path: it would now free the
                                                    * application's message.
                                                    */
                                                newTask->tp_MessageRIP = (struct Message*)L_GetTagDataPPC(PowerPCBase, TASKATTR_NOTIFYMSG, 0, taglist);

                                                taskPtr = (struct TaskPtr*)((ULONG)newTask + TASKPTR_AT);        //carved from the task block, see TASKPTR_AT
                                                taskPtr->tptr_Task = newTask;
                                                newTask->tp_TaskPtr = taskPtr;
                                                taskPtr->tptr_Node.ln_Name = newTask->tp_Task.tc_Node.ln_Name;

                                                L_ObtainSemaphorePPC(PowerPCBase, (struct SignalSemaphorePPC*)&PowerPCBase->pp_SemTaskList);
                                                L_AddTailPPC(PowerPCBase, (struct List*)&PowerPCBase->pp_AllTasks, (struct Node*)taskPtr);
                                                PowerPCBase->pp_NumAllTasks += 1;
                                                L_ReleaseSemaphorePPC(PowerPCBase, (struct SignalSemaphorePPC*)&PowerPCBase->pp_SemTaskList);

                                                LockMutexPPC(&PowerPCBase->pp_Mutex);

                                                if (newTask->tp_Flags & TASKPPCF_SYSTEM)
                                                {
                                                    PowerPCBase->pp_IdSysTasks += 1;
                                                    newTask->tp_Id = PowerPCBase->pp_IdSysTasks;
                                                }
                                                else
                                                {
                                                    PowerPCBase->pp_IdUsrTasks += 1;
                                                    newTask->tp_Id = PowerPCBase->pp_IdUsrTasks;
                                                }

                                                newTask->tp_Quantum = PowerPCBase->pp_StdQuantum;
                                                newTask->tp_Task.tc_State = TS_READY;
                                                /*
                                                    * tp_Desired IS COMPUTED HERE, NOT LEFT TO CPUStats,
                                                    * powerpc.p:9329-9337 inside IFNE NEWSCHEDULER:
                                                    *
                                                    *     lwz   r7,TASKPPC_NICE(r31)
                                                    *     addi  r8,r7,NICE_RANGE/2
                                                    *     slwi  r8,r8,2
                                                    *     lwz   r7,PPC_NICETAB(r23)
                                                    *     lwzx  r8,r7,r8
                                                    *     srwi  r8,r8,8
                                                    *     liw   r7,PRI_OFFSET*65536
                                                    *     divwu r0,r7,r8
                                                    *     stw   r0,TASKPPC_DESIRED(r31)
                                                    *
                                                    * which is CPUStats' formula with activity 0, since a
                                                    * task that has never run has no activity to measure.
                                                    *
                                                    * This said "= 0; //CPUStats computes it from the NICE
                                                    * table" and that mattered as soon as the V14 rule went
                                                    * in: priDecay declines to judge a task whose tp_Desired
                                                    * is zero -- it cannot, the quotient would be a division
                                                    * by zero -- so a new task took NO penalty until the
                                                    * first CPUStats pass, and a nice +19 task created and
                                                    * run inside that window was scheduled as nice 0.
                                                    *
                                                    * tp_Nice is already clamped to -20..20 above, so the
                                                    * index is 0..40 and in range. The table is read through
                                                    * pp_NICETable. It is in this FUNCTIONS hunk (supportppc.s
                                                    * NiceTable, S3) and C cannot name a data label there;
                                                    * it used to be GetNiceTable's copy in the SETUP hunk, by
                                                    * the address that hunk ran at, a Harrier's high alias
                                                    * 0xFFF13404, which this task read only through the
                                                    * vector window's PTE. tests/nicetable.
                                                    */
                                                newTask->tp_Desired = 0;

                                                if (PowerPCBase->pp_NICETable)
                                                {
                                                    const ULONG* niceTab = (const ULONG*)PowerPCBase->pp_NICETable;
                                                    ULONG weight = niceTab[(LONG)newTask->tp_Nice + (NICE_RANGE / 2)] >> 8;

                                                    if (weight)
                                                    {
                                                        newTask->tp_Desired = (PRI_OFFSET << 16) / weight;
                                                    }
                                                }
                                                newTask->tp_Flags |= TASKPPCF_CREATORPPC;

                                                InsertOnPri(PowerPCBase, (struct List*)&PowerPCBase->pp_ReadyTasks, newTask);

                                                PowerPCBase->pp_FlagReschedule = -1;

                                                FreeMutexPPC(&PowerPCBase->pp_Mutex);

                                                L_ObtainSemaphorePPC(PowerPCBase, (struct SignalSemaphorePPC*)&PowerPCBase->pp_SemSnoopList);

                                                struct SnoopData* currSnoop = (struct SnoopData*)PowerPCBase->pp_Snoop.mlh_Head;
                                                struct SnoopData* nextSnoop;

                                                while ((nextSnoop = (struct SnoopData*)currSnoop->sd_Node.ln_Succ) != NULL)
                                                {
                                                    if (currSnoop->sd_Type == SNOOP_START)
                                                    {
                                                        CallSnoop(currSnoop->sd_Code, currSnoop->sd_Data, (ULONG)newTask, myCode, (ULONG)currTask, CREATOR_PPC);
                                                    }
                                                    currSnoop = nextSnoop;
                                                }

                                                L_ReleaseSemaphorePPC(PowerPCBase, (struct SignalSemaphorePPC*)&PowerPCBase->pp_SemSnoopList);

                                                CauseDECInterrupt(PowerPCBase);

                                                currTask->tp_Flags &= ~TASKPPCF_CHOWN;

                                                return newTask;
                                            }
                                            FreeVec68K(PowerPCBase, memPort);
                                        }
                                        FreeVec68K(PowerPCBase, memFrameml);
                                    }
                                    FreeVec68K(PowerPCBase, memFrame);
                                }
                                FreeVec68K(PowerPCBase, memStackml);
                            }
                            FreeVec68K(PowerPCBase, (APTR)memStack);
                        }
                        FreeVec68K(PowerPCBase, memNameml);
                    }
                    FreeVec68K(PowerPCBase, memName);
                }
            }
            FreeVec68K(PowerPCBase, newTask);
        }
    }
    currTask->tp_Flags &= ~TASKPPCF_CHOWN;                              //R4: on failure too, as WarpOS ".end" (powerpc.p:9387-9393) and 17.13b ".SkipToEnd" (ppcfunctions.p:5409-5414). FIXES.md "CODE REVIEW OF lib/"
    return NULL;
}
