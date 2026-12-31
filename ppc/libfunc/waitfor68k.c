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
#pragma pack(pop)

#include <stddef.h>

#include "../libfunc.h"
#include "../support.h"
#include "../../src/powerpc.h"
#include "../../src/msgframe.h"
#include "../../src/constants.h"

LONG L_WaitFor68K(struct PrivatePPCBase* PowerPCBase, struct PPCArgs* PPStruct)
{
    DFUNC(kprintf("[PPC] IntWaitFor68K(%08x)\n", PPStruct));

    ULONG recvdSigs, signals;
    ULONG sigMask = SIGF_DOS;
    ULONG heldSigs = 0;     //Q2: signals no 68k mirror could take, given back when the call returns
    struct MsgFrame* deferred = NULL;   //Q1: an async call's reply that came during another wait

    struct TaskPPC* myTask = PowerPCBase->pp_ThisPPCProc;

    while (1)
    {
        recvdSigs = L_WaitPPC(PowerPCBase, myTask->tp_Task.tc_SigAlloc & 0xfffff100 & ~heldSigs);
        if (recvdSigs & sigMask)
        {
            if ((signals = recvdSigs & ~sigMask) != 0)
            {
                LockMutexPPC(&PowerPCBase->pp_Mutex);
                myTask->tp_Task.tc_SigRecvd |= signals;
                FreeMutexPPC(&PowerPCBase->pp_Mutex);
            }
            struct MsgFrame* myFrame;
            while ((myFrame = (struct MsgFrame*)L_GetMsgPPC(PowerPCBase, myTask->tp_Msgport)))
            {
                switch (myFrame->mf_Identifier)
                {
                    case ID_DONE:
                    {
                        /*
                         * Q1: WHILE AN ASYNC Run68K IS OUT, a reply that comes
                         * during any other wait -- Run68KLowLevel's, below --
                         * is that call's. It is kept and put back on the port
                         * when this wait ends, for WaitFor68K. myWaitFor68KLVO
                         * clears the flag before it waits, so its own wait
                         * takes the reply here as a normal call's.
                         */
                        if (myTask->tp_Flags & TASKPPCF_ASYNC68K)
                        {
                            deferred = myFrame;
                            break;
                        }
                        struct NewTask* myNewTask = (struct NewTask*)myTask;
                        if (!(myNewTask->nt_Task.pt_MirrorPort))
                        {
                            myNewTask->nt_Task.pt_MirrorPort = myFrame->mf_MirrorPort;
                            myNewTask->nt_Task.pt_Mirror68K = (struct Task*)myFrame->mf_Arg[0];
                        }

                        LockMutexPPC(&PowerPCBase->pp_Mutex);
                        myTask->tp_Task.tc_SigRecvd |= myFrame->mf_Signals | heldSigs;
                        FreeMutexPPC(&PowerPCBase->pp_Mutex);

                        L_CopyMemPPC(PowerPCBase, (APTR)&myFrame->mf_PPCArgs, (APTR)PPStruct, sizeof(struct PPCArgs));
                        FreeMsgFramePPC(PowerPCBase, myFrame);

                        return PPERR_SUCCESS;
                    }
                    case ID_TPPC:
                    {
                        SetupRunPPC(PowerPCBase, myFrame, TRUE);   /* nested: keeps the outer FPRs (starttask.c) */
                        break;
                    }
                    case ID_DNLL:
                    {
                        ULONG value = myFrame->mf_PPCArgs.PP_Regs[0];
                        FreeMsgFramePPC(PowerPCBase, myFrame);
                        if (heldSigs)       //Q2: as ID_DONE
                        {
                            LockMutexPPC(&PowerPCBase->pp_Mutex);
                            myTask->tp_Task.tc_SigRecvd |= heldSigs;
                            FreeMutexPPC(&PowerPCBase->pp_Mutex);
                        }
                        if (deferred)       //Q1: the async call's reply, back on the port for WaitFor68K
                        {
                            L_PutMsgPPC(PowerPCBase, myTask->tp_Msgport, (struct Message*)deferred);
                        }
                        return (LONG)value;
                    }
                    case ID_END:
                    {
                        KillTask(PowerPCBase, myFrame);
                        break;
                    }
                    default:
                    {
                        HaltError(ERR_EFIF);
                        break;
                    }
                }
            }
        }
        else
        {
            struct NewTask* myNewTask = (struct NewTask*)myTask;
            struct Task* mirror68K;
            if ((signals = recvdSigs & ~sigMask) != 0)
            {
                //X2: TO THE MIRROR THE TASK HOLDS, pt_Mirror68K. This read "pt_MirrorPort->mp_SigTask": that port is in Amiga memory (MirrorTask creates it with TF_PPC off), so every relay was a DSI proxied through the 68k, the PPC spinning with interrupts off until the answer -- subdemo 3, the first step that relays, froze the machine. pt_Mirror68K is set with pt_MirrorPort (:168, kernel.c:1569). WarpOS relays to CORE_PROC68K, held on the PPC side (powerpc.p:15697-15698). K2 had been overwriting pt_Mirror68K below the iframe. REVIEW-LIB.md X2
                if ((mirror68K = myNewTask->nt_Task.pt_Mirror68K) && (!(PowerPCBase->pp_Public.PPC_Flags & LIB_FLAGPPC_SCC)))
                {
                    L_Signal68K(PowerPCBase, mirror68K, signals);
                }
                else
                {
                    //Q2: NO MIRROR TO RELAY THEM TO -- a CreateTaskPPC task before its first Run68K returns (pt_MirrorPort is set from its ID_DONE), or SetCPUComm. WaitPPC has already cleared them, so dropping them lost them for good (17.13b too, ".WasNoMsg -- No 68k mirror exists (yet)"). Keep them, out of the wait, for this task. WarpOS always has CORE_PROC68K to relay to (powerpc.p:15694-15700). REVIEW-LIB.md Q2
                    heldSigs |= signals;
                }
            }
        }
    }
    return 0;
}

LONG L_WaitFor68K_LVO(struct PrivatePPCBase* PowerPCBase, struct PPCArgs* PPStruct)
{
    struct TaskPPC* myTask = PowerPCBase->pp_ThisPPCProc;

    if (!(myTask->tp_Flags & TASKPPCF_ASYNC68K))
    {
        return PPERR_WAITERR;
    }
    myTask->tp_Flags &= ~TASKPPCF_ASYNC68K;

    return L_WaitFor68K(PowerPCBase, PPStruct);
}
