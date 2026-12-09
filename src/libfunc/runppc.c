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
#include "../powerpc_private.h"

#define DFUNC(x) x

asm(
"           .globl _L_RunPPC    \n"
"_L_RunPPC:                     \n"
"           movem.l d1-a6,-(a7) \n"
"           bsr _L_RunPPC_      \n"
"           movem.l (a7)+,d1-a6 \n"
"           rts                 \n"
);

LONG L_RunPPC_(REGARG(struct PPCArgs* PPStruct, "a0"), REGARG(struct PrivatePPCBase* PowerPCBase, "a6"))
{
    struct ExecBase* SysBase      = PowerPCBase->pp_Public.PPC_SysLib;
    struct Task* thisTask         = FindTask(NULL);
    struct Process* thisProc      = (struct Process*)thisTask;
    struct NewTask* newPPCTask = NULL;
    struct CommandLineInterface* comLineInt;
    APTR   stackPP;
    ULONG  stackMem, stackSize = 0, taskName;
    UWORD  cmndSize;
    STRPTR cmndName;

    DFUNC(bug("[PPC] powerpc.library/RunPPC(%08lx)\n", (ULONG)PPStruct));

    if (thisTask->tc_Node.ln_Type != NT_PROCESS)
    {
        return (PPERR_MISCERR);
    }

    struct MirrorTask* myMirror = FindMirror(PowerPCBase, thisTask);

    if (myMirror)
    {
        if (myMirror->mt_Flags & PPF_ASYNC)
        {
            return (PPERR_ASYNCERR);
        }
    }

    stackPP = NULL;

    if ((PPStruct->PP_Stack) && (PPStruct->PP_StackSize))
    {
        if (PPStruct->PP_Flags & PPF_ASYNC)
        {
            return (PPERR_MISCERR);
        }
        if (!(stackPP = AllocVec32(PPStruct->PP_StackSize, MEMF_PUBLIC|MEMF_REVERSE)))
        {
            return (PPERR_MISCERR);
        }
        CopyMem((const APTR)PPStruct->PP_Stack, stackPP, PPStruct->PP_StackSize);
    }

    if (!(myMirror))
    {
        ULONG hadPPC = thisTask->tc_Flags & TF_PPC;     //put back as found if the setup fails

        thisTask->tc_Flags &= ~TF_PPC;                  //the entry and its port in Amiga memory

        if (!(myMirror = (struct MirrorTask*)AllocVec(sizeof(struct MirrorTask), (MEMF_PUBLIC | MEMF_CLEAR))))
        {
            thisTask->tc_Flags |= hadPPC;
            if (stackPP)
            {
                FreeVec32(stackPP);
            }
            return (PPERR_MISCERR);
        }

        if(!(myMirror->mt_Port = CreateMsgPort()))
        {
            FreeVec(myMirror);
            thisTask->tc_Flags |= hadPPC;
            if (stackPP)
            {
                FreeVec32(stackPP);
            }
            return (PPERR_MISCERR);
        }

        myMirror->mt_Task    = thisTask;
        myMirror->mt_PPCTask = NULL;

        stackSize = ((((ULONG)(thisTask->tc_SPUpper) - (ULONG)(thisTask->tc_SPLower)) | 0x80000) & -128);

        if (!(stackMem = (ULONG)AllocVec32((stackSize + 2048), MEMF_PUBLIC | MEMF_REVERSE)))
        {
            DeleteMsgPort(myMirror->mt_Port);
            FreeVec(myMirror);
            thisTask->tc_Flags |= hadPPC;
            if (stackPP)
            {
                FreeVec32(stackPP);
            }
            return (PPERR_MISCERR);
        }

        newPPCTask = (struct NewTask*)stackMem;

        for (int n=0; n<(sizeof(struct NewTask)/4); n++)
        {
            *((ULONG*)(stackMem)) = 0;
            stackMem +=4;
        }

        if (comLineInt = (struct CommandLineInterface*)((ULONG)(thisProc->pr_CLI <<2)))
        {
            if (!(cmndName = (STRPTR)((ULONG)(comLineInt->cli_CommandName <<2))))
            {
                cmndName = (STRPTR)thisTask->tc_Node.ln_Name;
                cmndSize = 255;
            }
            else
            {
                cmndSize = *((UBYTE*)(cmndName));
                cmndName += 1;
            }

        }
        else
        {
            cmndName = (STRPTR)thisTask->tc_Node.ln_Name;
            cmndSize = 255;
        }

        char* destName = (char*)((ULONG)&newPPCTask->nt_Name);

        ULONG pointer = 0;

        while ((cmndName[pointer]) && (pointer < (cmndSize + 1)))
        {
            destName[pointer] = cmndName[pointer];
            pointer += 1;
        }
        ULONG appendix = (ULONG)&destName[pointer];
        *((ULONG*)(appendix)) = ID_PPC;

        thisTask->tc_Flags |= TF_PPC;

        Disable();

        AddHead((struct List*)&PowerPCBase->pp_MirrorList, (struct Node*)myMirror);     //M3: listed last, once all it needs exists

        Enable();
    }

    struct MsgFrame* myFrame = CreateMsgFrame(PowerPCBase);

    myFrame->mf_Message.mn_Length       = MSGLEN;
    myFrame->mf_Identifier              = ID_TPPC;
    myFrame->mf_Message.mn_Node.ln_Type = NT_MESSAGE;
    myFrame->mf_Message.mn_Node.ln_Name = (APTR)stackSize;
    myFrame->mf_Message.mn_ReplyPort    = myMirror->mt_Port;
    myFrame->mf_MirrorPort              = myMirror->mt_Port;
    myFrame->mf_PPCTask                 = myMirror->mt_PPCTask;
    /*
     * THE SIGNALS SENT ARE TAKEN OFF THIS TASK -- M4 (REVIEW-LIB.md, 10 Nov 2026).
     * mf_Signals was built from tc_SigRecvd and left there, so the first Wait in
     * myWaitForPPC returned the same bits at once and sent them again as ID_LLPP:
     * a signal pending when RunPPC was called reached the PPC twice. 17.13b clears
     * what it sends (powerpc.s:3744-3747: bclr, and, eor); WarpOS does it under
     * Forbid (powerpc.s:3969-3980, and after a 68k job :4131-4142), and so does
     * this library's PPC side for Run68K (functionsppc.c:96-97). exec's SetSignal
     * fetches and clears in one step, as the DONE frame in myWaitForPPC already
     * does (item 20); 17.13b's xor is not atomic. The mirror's own port bit is
     * left alone. tests/runppc68k.c.
     */
    ULONG sendMask = 0xfffff000UL & ~(1UL << (ULONG)myMirror->mt_Port->mp_SigBit);

    myFrame->mf_Signals                 = SetSignal(0L, sendMask) & sendMask;
    myFrame->mf_Arg[0]                  = (ULONG)newPPCTask;
    myFrame->mf_Arg[1]                  = thisTask->tc_SigAlloc;
    myFrame->mf_Arg[2]                  = (ULONG)thisTask;

//    MyCopy((APTR)PPStruct, &myFrame->mf_PPCArgs, (sizeof(struct PPCArgs)/4)-1);

    CopyMemQuick((APTR)PPStruct, (APTR)(&myFrame->mf_PPCArgs), sizeof(struct PPCArgs));
    myFrame->mf_PPCArgs.PP_Stack = stackPP;     //the copy, or NULL: the PPC side reads its stack arguments here

    SendMsgFrame(PowerPCBase, myFrame);

    if (PPStruct->PP_Flags & PPF_ASYNC)     //M6: a bit, as the stack test above
    {
        myMirror->mt_Flags = PPStruct->PP_Flags;
        return (PPERR_SUCCESS);
    }
    myMirror->mt_Flags = ((PPStruct->PP_Flags) | PPF_ASYNC);

    LONG status = WaitForPPC(PPStruct);

    if (stackPP)
    {
        FreeVec32(stackPP);
    }
    return status;

    return PPERR_MISCERR;
}
