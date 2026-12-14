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

#include <exec/types.h>
#include <common/compiler.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <proto/exec.h>
#include <proto/powerpc.h>

#include "../libstructs.h"
#include "../powerpc.h"
#include "../constants.h"
#include "../support.h"
#include "../asmstubs.h"
#include "../powerpc_private.h"

#define DFUNC(x) x

LONG L_WaitForPPC(REGARG(struct PPCArgs* PPStruct, "a0"), REGARG(struct PrivatePPCBase* PowerPCBase, "a6"))
{
    struct MsgFrame* myFrame;
    struct ExecBase* SysBase            = PowerPCBase->pp_Public.PPC_SysLib;
    struct Task* thisTask               = SysBase->ThisTask;

    DFUNC(bug("[PPC] powerpc.library/WaitForPPC(%08lx)\n", (ULONG)PPStruct));

    ULONG Signals;

    struct MirrorTask* myMirror = FindMirror(PowerPCBase, thisTask);

    if (myMirror)
    {
        if ((myMirror->mt_Flags) & PPF_ASYNC)
        {
            ((myMirror->mt_Flags) ^= PPF_ASYNC);
        }
        else
        {
            return (PPERR_WAITERR);
        }

        ULONG andTemp = ~(0xfff
                          + (1 << (ULONG)myMirror->mt_Port->mp_SigBit));

        while (1)
        {
            while (1)
            {
                Signals = IsListEmpty((struct List*)
                                      &myMirror->mt_Port->mp_MsgList)
                            ? Wait((ULONG)thisTask->tc_SigAlloc & 0xfffff000)
                            : (ULONG)(1 << (ULONG)myMirror->mt_Port->mp_SigBit);

                if (Signals & (1 << (ULONG)myMirror->mt_Port->mp_SigBit))
                {
                    break;
                }
                else if (Signals & andTemp)
                {
                    struct MsgFrame* crossFrame = CreateMsgFrame(PowerPCBase);
                    crossFrame->mf_Identifier   = ID_LLPP;
                    crossFrame->mf_Signals      = (Signals & andTemp);
                    crossFrame->mf_Arg[0]       = (ULONG)thisTask;
                    SendMsgFrame(PowerPCBase, crossFrame);
                }
            }
            thisTask->tc_SigRecvd |= (Signals & andTemp);
            while (myFrame = (struct MsgFrame*)GetMsg(myMirror->mt_Port))
            {
                if (myFrame->mf_Identifier == ID_T68K)
                {

                    thisTask->tc_SigAlloc = myFrame->mf_Arg[0]
                                          | (1 << (ULONG)myMirror->mt_Port->mp_SigBit);
                    thisTask->tc_SigRecvd |= myFrame->mf_Signals;
                    myMirror->mt_PPCTask = myFrame->mf_PPCTask;

                    Run68KCode(SysBase, &myFrame->mf_PPCArgs);

                    /* not cleared: the copy below overwrites all 192 bytes (G1 D) */
                    struct MsgFrame* doneFrame = CreateMsgFrameNoClear(PowerPCBase);

                    CopyMemQuick((APTR)myFrame, (APTR)doneFrame, sizeof(struct MsgFrame));

                    doneFrame->mf_Identifier = ID_DONE;

                    doneFrame->mf_Signals    = SetSignal(0L, andTemp)
                                                   & andTemp;
                    doneFrame->mf_Arg[0]     = (ULONG)thisTask;
                    doneFrame->mf_Arg[1]     = thisTask->tc_SigAlloc;

                    SendMsgFrame(PowerPCBase, doneFrame);
                    FreeMsgFrame(PowerPCBase, myFrame);
                }
                else if (myFrame->mf_Identifier == ID_FPPC)
                {
                    thisTask->tc_SigRecvd |= myFrame->mf_Signals;
                    myMirror->mt_PPCTask = myFrame->mf_PPCTask;

                    //MyCopy(&myFrame->mf_PPCArgs, (APTR)PPStruct, (sizeof(struct PPCArgs)/4)-1);

                    CopyMemQuick((APTR)(&myFrame->mf_PPCArgs.PP_Regs), (APTR)(&PPStruct->PP_Regs),
                                 sizeof(PPStruct->PP_Regs) + sizeof(PPStruct->PP_FRegs));
                    FreeMsgFrame(PowerPCBase, myFrame);
                    return (PPERR_SUCCESS);
                }
                else if (myFrame->mf_Identifier == ID_FAIL)
                {
                    /*
                        The PPC task crashed (CommonExcError, kernel.c). Drop the mirror,
                        without sending ID_END back to a task that is gone, and fail the
                        call; the next RunPPC of this process starts a fresh PPC task.
                    */
                    FreeMsgFrame(PowerPCBase, myFrame);
                    commonRemTask(NULL, 1, SysBase);
                    return (PPERR_MISCERR);
                }
                else if (myFrame->mf_Identifier == ID_END)
                {
                    FreeMsgFrame(PowerPCBase, myFrame);
                    commonRemTask(NULL, 1, SysBase);
                    void (*RemTask_ptr)(REGARG(struct Task*, "a1"), REGARG(struct ExecBase*, "a6")) = PowerPCBase->pp_OldRemTask;
                    if (RemTask_ptr){
                        RemTask_ptr(NULL, SysBase);
                    } else {
                        RemTask(NULL);
                    }
                    break;
                }
                else
                {
                    FreeMsgFrame(PowerPCBase, myFrame);
                    //PrintError(SysBase, "68K mirror task received illegal command packet");
                }
            }
        }

    }
    return (PPERR_WAITERR);
}
