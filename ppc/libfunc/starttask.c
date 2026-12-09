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

#include "../libfunc.h"
#include "../support.h"
#include "../../src/powerpc.h"
#include "../../src/constants.h"

#define DFUNC(x) x

VOID RunCPP(struct iframe* frame, ULONG Code, APTR args);

void  __attribute__((used)) __stub_runcpp() {
__asm__("\n"
"RunCPP:                                            \n"
"       stwu    %%r1,-256(%%r1)                     \n"
"       stw     %%r3,200(%%r1)                      \n"

"       stw     %%r3,%[IF_CONTEXT_GPR]+12(%%r3)     \n"
"       la      %%r3,%[IF_CONTEXT_GPR](%%r3)        \n"
"       stw     %%r0,0(%%r3)                        \n"
"       mflr    %%r0                                \n"
"       stwu    %%r0,4(%%r3)                        \n"
"       stwu    %%r2,4(%%r3)                        \n"
"       stwu    %%r4,8(%%r3)                        \n"
"       stwu    %%r5,4(%%r3)                        \n"
"       stwu    %%r6,4(%%r3)                        \n"
"       stwu    %%r7,4(%%r3)                        \n"
"       stwu    %%r8,4(%%r3)                        \n"
"       stwu    %%r9,4(%%r3)                        \n"
"       stwu    %%r10,4(%%r3)                       \n"
"       stwu    %%r11,4(%%r3)                       \n"
"       stwu    %%r12,4(%%r3)                       \n"
"       stwu    %%r13,4(%%r3)                       \n"
"       stwu    %%r14,4(%%r3)                       \n"
"       stwu    %%r15,4(%%r3)                       \n"
"       stwu    %%r16,4(%%r3)                       \n"
"       stwu    %%r17,4(%%r3)                       \n"
"       stwu    %%r18,4(%%r3)                       \n"
"       stwu    %%r19,4(%%r3)                       \n"
"       stwu    %%r20,4(%%r3)                       \n"
"       stwu    %%r21,4(%%r3)                       \n"
"       stwu    %%r22,4(%%r3)                       \n"
"       stwu    %%r23,4(%%r3)                       \n"
"       stwu    %%r24,4(%%r3)                       \n"
"       stwu    %%r25,4(%%r3)                       \n"
"       stwu    %%r26,4(%%r3)                       \n"
"       stwu    %%r27,4(%%r3)                       \n"
"       stwu    %%r28,4(%%r3)                       \n"
"       stwu    %%r29,4(%%r3)                       \n"
"       stwu    %%r30,4(%%r3)                       \n"
"       stwu    %%r31,4(%%r3)                       \n"

"       stfdu   %%f0,4(%%r3)                        \n"
"       stfdu   %%f1,8(%%r3)                        \n"
"       stfdu   %%f2,8(%%r3)                        \n"
"       stfdu   %%f3,8(%%r3)                        \n"
"       stfdu   %%f4,8(%%r3)                        \n"
"       stfdu   %%f5,8(%%r3)                        \n"
"       stfdu   %%f6,8(%%r3)                        \n"
"       stfdu   %%f7,8(%%r3)                        \n"
"       stfdu   %%f8,8(%%r3)                        \n"
"       stfdu   %%f9,8(%%r3)                        \n"
"       stfdu   %%f10,8(%%r3)                       \n"
"       stfdu   %%f11,8(%%r3)                       \n"
"       stfdu   %%f12,8(%%r3)                       \n"
"       stfdu   %%f13,8(%%r3)                       \n"
"       stfdu   %%f14,8(%%r3)                       \n"
"       stfdu   %%f15,8(%%r3)                       \n"
"       stfdu   %%f16,8(%%r3)                       \n"
"       stfdu   %%f17,8(%%r3)                       \n"
"       stfdu   %%f18,8(%%r3)                       \n"
"       stfdu   %%f19,8(%%r3)                       \n"
"       stfdu   %%f20,8(%%r3)                       \n"
"       stfdu   %%f21,8(%%r3)                       \n"
"       stfdu   %%f22,8(%%r3)                       \n"
"       stfdu   %%f23,8(%%r3)                       \n"
"       stfdu   %%f24,8(%%r3)                       \n"
"       stfdu   %%f25,8(%%r3)                       \n"
"       stfdu   %%f26,8(%%r3)                       \n"
"       stfdu   %%f27,8(%%r3)                       \n"
"       stfdu   %%f28,8(%%r3)                       \n"
"       stfdu   %%f29,8(%%r3)                       \n"
"       stfdu   %%f30,8(%%r3)                       \n"
"       stfdu   %%f31,8(%%r3)                       \n"

"       lwz     %%r7,%[PP_STACK](%%r5)              \n"
"       lwz     %%r8,%[PP_STACKSIZE](%%r5)          \n"

"       mr.     %%r7,%%r7                           \n"
"       beq     .noStack                            \n"
"                                                   \n"
"       mr.     %%r8,%%r8                           \n"
"       beq    .noStack                             \n"
"                                                   \n"
"       mr      %%r9,%%r1                           \n"
"       sub     %%r1,%%r1,%%r8                      \n"
"       subi    %%r1,%%r1,24                        \n"
"       clrrwi  %%r1,%%r1,5                         \n"
"       addi    %%r10,%%r1,23                       \n"
"       subi    %%r11,%%r7,1                        \n"
"                                                   \n"
".copyStack:                                        \n"
"        lbzu    %%r12,1(%%r11)                     \n"
"        stbu    %%r12,1(%%r10)                     \n"
"        subi    %%r8,%%r8,1                        \n"
"        mr.     %%r8,%%r8                          \n"
"        bne     .copyStack                         \n"
"                                                   \n"
"        stw     %%r9,0(%%r1)                       \n"
"        b       .doneStack                         \n"
"                                                   \n"
".noStack:                                          \n"
"        mr      %%r9,%%r1                          \n"
"        subi    %%r1,%%r1,68                       \n"
"        clrrwi  %%r1,%%r1,5                        \n"
"        stw     %%r9,0(%%r1)                       \n"
".doneStack:                                        \n"
"        mr      %%r14,%%r5                         \n"
"        mtlr    %%r4                               \n"

"       lwz	    %%r2,%[PP_REGS]+12*4(%%r14)         \n"
"       lwz	    %%r3,%[PP_REGS]+0*4(%%r14)          \n"
"       lwz	    %%r4,%[PP_REGS]+1*4(%%r14)          \n"
"       lwz	    %%r5,%[PP_REGS]+8*4(%%r14)          \n"
"       lwz	    %%r6,%[PP_REGS]+9*4(%%r14)          \n"
"       lwz	    %%r22,%[PP_REGS]+2*4(%%r14)         \n"
"       lwz	    %%r23,%[PP_REGS]+3*4(%%r14)         \n"
"       lwz	    %%r24,%[PP_REGS]+4*4(%%r14)         \n"
"       lwz	    %%r25,%[PP_REGS]+5*4(%%r14)         \n"
"       lwz	    %%r26,%[PP_REGS]+6*4(%%r14)         \n"
"       lwz	    %%r27,%[PP_REGS]+7*4(%%r14)         \n"
"       lwz	    %%r28,%[PP_REGS]+10*4(%%r14)        \n"
"       lwz	    %%r29,%[PP_REGS]+11*4(%%r14)        \n"
"       lwz	    %%r30,%[PP_REGS]+13*4(%%r14)        \n"
"       lwz	    %%r31,%[PP_REGS]+14*4(%%r14)        \n"
"       lfd	    %%f1,%[PP_FREGS]+0*8(%%r14)         \n"
"       lfd	    %%f2,%[PP_FREGS]+1*8(%%r14)         \n"
"       lfd	    %%f3,%[PP_FREGS]+2*8(%%r14)         \n"
"       lfd	    %%f4,%[PP_FREGS]+3*8(%%r14)         \n"
"       lfd	    %%f5,%[PP_FREGS]+4*8(%%r14)         \n"
"       lfd	    %%f6,%[PP_FREGS]+5*8(%%r14)         \n"
"       lfd	    %%f7,%[PP_FREGS]+6*8(%%r14)         \n"
"       lfd	    %%f8,%[PP_FREGS]+7*8(%%r14)         \n"
"       li      %%r0,0                              \n"
"       mr      %%r7,%%r0                           \n"
"       mr      %%r8,%%r0                           \n"
"       mr      %%r9,%%r0                           \n"
"       mr      %%r10,%%r0                          \n"
"       mr      %%r11,%%r0                          \n"
"       mr      %%r12,%%r0                          \n"
"       mr      %%r20,%%r0                          \n"
"       mr      %%r21,%%r0                          \n"

"       lwz     %%r15,%[PP_FLAGS](%%r14)            \n"
"       rlwinm. %%r16,%%r15,(32-%[PPB_LINEAR]),31,31\n"
"       beq     .notLinear                          \n"

"       mr      %%r5,%%r22                          \n"
"       mr      %%r6,%%r23                          \n"
"       mr      %%r7,%%r24                          \n"
"       mr      %%r8,%%r25                          \n"
"       mr      %%r9,%%r26                          \n"
"       mr      %%r10,%%r2                          \n"

".notLinear:                                        \n"
"        mr      %%r14,%%r0                         \n"
"        mr      %%r16,%%r0                         \n"
"        mr      %%r17,%%r0                         \n"
"        mr      %%r18,%%r0                         \n"
"        mr      %%r19,%%r0                         \n"

"       rlwinm. %%r15,%%r15,(32-%[PPB_THROW]),31,31 \n"
"       mr      %%r15,%%r0                          \n"
"       lis     %%r0,0x8765                         \n"
"       ori     %%r0,%%r0,0x8280                    \n"
"       beq     .noThrow                            \n"

"        trap                                       \n"

".noThrow:                                          \n"
"       blrl                                        \n"

"       lwz     %%r1,0(%%r1)                        \n"
"       lwz     %%r14,200(%%r1)                     \n"
"       la      %%r14,%[IF_CONTEXT_GPR](%%r14)      \n"
"       lwz     %%r15,5*4(%%r14)                    \n"
"       lwz     %%r16,%[PP_FLAGS](%%r15)            \n"
"       rlwinm. %%r16,%%r16,(32-%[PPB_LINEAR]),31,31\n"
"       beq     .notLinear2                         \n"

"       mr      %%r22,%%r5                          \n"
"       mr      %%r23,%%r6                          \n"
"       mr      %%r24,%%r7                          \n"
"       mr      %%r25,%%r8                          \n"
"       mr      %%r26,%%r9                          \n"
"       mr      %%r27,%%r10                         \n"

".notLinear2:                                       \n"
"       stw     %%r2,%[PP_REGS]+12*4(%%r15)         \n"
"       stw     %%r3,%[PP_REGS]+0*4(%%r15)          \n"
"       stw     %%r4,%[PP_REGS]+1*4(%%r15)          \n"
"       stw     %%r5,%[PP_REGS]+8*4(%%r15)          \n"
"       stw     %%r6,%[PP_REGS]+9*4(%%r15)          \n"
"       stw     %%r22,%[PP_REGS]+2*4(%%r15)         \n"
"       stw     %%r23,%[PP_REGS]+3*4(%%r15)         \n"
"       stw     %%r24,%[PP_REGS]+4*4(%%r15)         \n"
"       stw     %%r25,%[PP_REGS]+5*4(%%r15)         \n"
"       stw     %%r26,%[PP_REGS]+6*4(%%r15)         \n"
"       stw     %%r27,%[PP_REGS]+7*4(%%r15)         \n"
"       stw     %%r28,%[PP_REGS]+10*4(%%r15)        \n"
"       stw     %%r29,%[PP_REGS]+11*4(%%r15)        \n"
"       stw     %%r30,%[PP_REGS]+13*4(%%r15)        \n"
"       stw     %%r31,%[PP_REGS]+14*4(%%r15)        \n"
"       stfd    %%f1,%[PP_FREGS]+0*8(%%r15)         \n"
"       stfd    %%f2,%[PP_FREGS]+1*8(%%r15)         \n"
"       stfd    %%f3,%[PP_FREGS]+2*8(%%r15)         \n"
"       stfd    %%f4,%[PP_FREGS]+3*8(%%r15)         \n"
"       stfd    %%f5,%[PP_FREGS]+4*8(%%r15)         \n"
"       stfd    %%f6,%[PP_FREGS]+5*8(%%r15)         \n"
"       stfd    %%f7,%[PP_FREGS]+6*8(%%r15)         \n"
"       stfd    %%f8,%[PP_FREGS]+7*8(%%r15)         \n"

"       mr      %%r3,%%r14                          \n"
"       lwz     %%r0,0(%%r3)                        \n"
"       lwzu    %%r14,4(%%r3)                       \n"
"       mtlr    %%r14                               \n"
"       lwzu    %%r2,4(%%r3)                        \n"
"       lwzu    %%r4,8(%%r3)                        \n"
"       lwzu    %%r5,4(%%r3)                        \n"
"       lwzu    %%r6,4(%%r3)                        \n"
"       lwzu    %%r7,4(%%r3)                        \n"
"       lwzu    %%r8,4(%%r3)                        \n"
"       lwzu    %%r9,4(%%r3)                        \n"
"       lwzu    %%r10,4(%%r3)                       \n"
"       lwzu    %%r11,4(%%r3)                       \n"
"       lwzu    %%r12,4(%%r3)                       \n"
"       lwzu    %%r13,4(%%r3)                       \n"
"       lwzu    %%r14,4(%%r3)                       \n"
"       lwzu    %%r15,4(%%r3)                       \n"
"       lwzu    %%r16,4(%%r3)                       \n"
"       lwzu    %%r17,4(%%r3)                       \n"
"       lwzu    %%r18,4(%%r3)                       \n"
"       lwzu    %%r19,4(%%r3)                       \n"
"       lwzu    %%r20,4(%%r3)                       \n"
"       lwzu    %%r21,4(%%r3)                       \n"
"       lwzu    %%r22,4(%%r3)                       \n"
"       lwzu    %%r23,4(%%r3)                       \n"
"       lwzu    %%r24,4(%%r3)                       \n"
"       lwzu    %%r25,4(%%r3)                       \n"
"       lwzu    %%r26,4(%%r3)                       \n"
"       lwzu    %%r27,4(%%r3)                       \n"
"       lwzu    %%r28,4(%%r3)                       \n"
"       lwzu    %%r29,4(%%r3)                       \n"
"       lwzu    %%r30,4(%%r3)                       \n"
"       lwzu    %%r31,4(%%r3)                       \n"

"       lfdu    %%f0,4(%%r3)                        \n"
"       lfdu    %%f1,8(%%r3)                        \n"
"       lfdu    %%f2,8(%%r3)                        \n"
"       lfdu    %%f3,8(%%r3)                        \n"
"       lfdu    %%f4,8(%%r3)                        \n"
"       lfdu    %%f5,8(%%r3)                        \n"
"       lfdu    %%f6,8(%%r3)                        \n"
"       lfdu    %%f7,8(%%r3)                        \n"
"       lfdu    %%f8,8(%%r3)                        \n"
"       lfdu    %%f9,8(%%r3)                        \n"
"       lfdu    %%f10,8(%%r3)                       \n"
"       lfdu    %%f11,8(%%r3)                       \n"
"       lfdu    %%f12,8(%%r3)                       \n"
"       lfdu    %%f13,8(%%r3)                       \n"
"       lfdu    %%f14,8(%%r3)                       \n"
"       lfdu    %%f15,8(%%r3)                       \n"
"       lfdu    %%f16,8(%%r3)                       \n"
"       lfdu    %%f17,8(%%r3)                       \n"
"       lfdu    %%f18,8(%%r3)                       \n"
"       lfdu    %%f19,8(%%r3)                       \n"
"       lfdu    %%f20,8(%%r3)                       \n"
"       lfdu    %%f21,8(%%r3)                       \n"
"       lfdu    %%f22,8(%%r3)                       \n"
"       lfdu    %%f23,8(%%r3)                       \n"
"       lfdu    %%f24,8(%%r3)                       \n"
"       lfdu    %%f25,8(%%r3)                       \n"
"       lfdu    %%f26,8(%%r3)                       \n"
"       lfdu    %%f27,8(%%r3)                       \n"
"       lfdu    %%f28,8(%%r3)                       \n"
"       lfdu    %%f29,8(%%r3)                       \n"
"       lfdu    %%f30,8(%%r3)                       \n"
"       lfdu    %%f31,8(%%r3)                       \n"

"       lwz     %%r3,200(%%r1)                      \n"
"       lwz     %%r1,0(%%r1)                        \n"
"       blr                                         \n"
:
:[IF_CONTEXT_GPR]"i"(__builtin_offsetof(struct iframe, if_Context)),
 [PP_STACK]"i"(__builtin_offsetof(struct PPCArgs, PP_Stack)),
 [PP_STACKSIZE]"i"(__builtin_offsetof(struct PPCArgs, PP_StackSize)),
 [PP_REGS]"i"(__builtin_offsetof(struct PPCArgs, PP_Regs)),
 [PP_FREGS]"i"(__builtin_offsetof(struct PPCArgs, PP_FRegs)),
 [PP_FLAGS]"i"(__builtin_offsetof(struct PPCArgs, PP_Flags)),
 [PPB_LINEAR]"i"(1),
 [PPB_THROW]"i"(2)
);

    __builtin_unreachable();
}

void SetupRunPPC(struct PrivatePPCBase* PowerPCBase, struct MsgFrame* myFrame)
{
    LockMutexPPC(&PowerPCBase->pp_Mutex);
    struct TaskPPC* myTask = PowerPCBase->pp_ThisPPCProc;
    myTask->tp_Task.tc_SigRecvd |= myFrame->mf_Signals;
    FreeMutexPPC(&PowerPCBase->pp_Mutex);

    ULONG myCode = (ULONG)myFrame->mf_PPCArgs.PP_Code + myFrame->mf_PPCArgs.PP_Offset;
    if (myFrame->mf_PPCArgs.PP_Offset)
    {
        myCode = *((ULONG*)(myCode + 2));
    }

    L_ObtainSemaphorePPC(PowerPCBase, (struct SignalSemaphorePPC*)&PowerPCBase->pp_SemSnoopList);
    struct SnoopData* currSnoop = (struct SnoopData*)PowerPCBase->pp_Snoop.mlh_Head;
    struct SnoopData* nextSnoop;
    while ((nextSnoop = (struct SnoopData*)currSnoop->sd_Node.ln_Succ))
    {
        if (currSnoop->sd_Type == SNOOP_START)
        {
            CallSnoop(currSnoop->sd_Code, currSnoop->sd_Data, (ULONG)myTask, myCode, myFrame->mf_Arg[2], CREATOR_68K);
        }
        currSnoop = nextSnoop;
    }
    L_ReleaseSemaphorePPC(PowerPCBase, (struct SignalSemaphorePPC*)&PowerPCBase->pp_SemSnoopList);

    /* assign the 68k mask over this task's -- Sonnet's StartCode does
     * exactly this here, ppcfunctions.p:10334-10335; see kernel.c's ID_DONE
     * handler for the other sites and the reasoning */
    myTask->tp_Task.tc_SigAlloc = myFrame->mf_Arg[1];

    struct iframe storeFrame;

    RunCPP((struct iframe*)&storeFrame, myCode, &myFrame->mf_PPCArgs);
    
    struct MsgFrame* newFrame = CreateMsgFramePPC(PowerPCBase);

    newFrame->mf_Identifier = ID_FPPC;
    newFrame->mf_Message.mn_Length = MSGLEN;
    newFrame->mf_Message.mn_Node.ln_Type = NT_MESSAGE;

    LockMutexPPC(&PowerPCBase->pp_Mutex);

    newFrame->mf_Arg[0]  = myTask->tp_Task.tc_SigAlloc;
    newFrame->mf_Signals = myTask->tp_Task.tc_SigRecvd & 0xfffff000;
    myTask->tp_Task.tc_SigRecvd &= 0xfff;

    FreeMutexPPC(&PowerPCBase->pp_Mutex);

    newFrame->mf_Message.mn_ReplyPort = myFrame->mf_Message.mn_ReplyPort;
    newFrame->mf_PPCTask = myTask;

    L_CopyMemPPC(PowerPCBase, &myFrame->mf_PPCArgs.PP_Regs, &newFrame->mf_PPCArgs.PP_Regs, (15*4) + (8*8));

    SendMsgFramePPC(PowerPCBase, newFrame);
    FreeMsgFramePPC(PowerPCBase, myFrame);

    return;
}

void L_StartTask(struct PrivatePPCBase* PowerPCBase, struct MsgFrame* myFrame)
{
    DFUNC(kprintf("[PPC] powerpc.library/StartTask(%08x)\n", myFrame));

    SetupRunPPC(PowerPCBase, myFrame);

    struct TaskPPC* myTask = PowerPCBase->pp_ThisPPCProc;
    struct PrivateTask* myPTask = (struct PrivateTask*)myTask;
    struct MsgFrame* newFrame;
    struct Task* mirror68K;
    ULONG signals;
    ULONG mask;

    while(1)
    {
        signals = L_WaitPPC(PowerPCBase, myTask->tp_Task.tc_SigAlloc & 0xfffff100);

        if (signals & SIGF_DOS)
        {
            if ((mask = signals & ~SIGF_DOS))
            {
                LockMutexPPC(&PowerPCBase->pp_Mutex);

                myTask->tp_Task.tc_SigRecvd |= mask;

                FreeMutexPPC(&PowerPCBase->pp_Mutex);
            }
            while ((newFrame = (struct MsgFrame*)L_GetMsgPPC(PowerPCBase, myTask->tp_Msgport)))
            {
                switch (newFrame->mf_Identifier)
                {
                    case ID_TPPC:
                    {
                        kprintf("[PPC] Calling SetupRunPPC\n");
                        SetupRunPPC(PowerPCBase, newFrame);
                        break;
                    }
                    case ID_END:
                    {
                        KillTask(PowerPCBase, newFrame);
                        break;
                    }
                    default:
                    {
                        HaltError(0xBAD0BAD0);
                        break; //error
                    }
                }
            }
        }
        else if ((mask = signals & ~SIGF_DOS))
        {
            //X2: to pt_Mirror68K, as myWaitFor68K -- "pt_MirrorPort->mp_SigTask" read the 68k caller's port, a DSI through the 68k on every relay. DispatchPPC sets both (kernel.c:1569-1570). REVIEW-LIB.md X2
            if ((mirror68K = myPTask->pt_Mirror68K))
            {
                L_Signal68K(PowerPCBase, mirror68K, mask);
            }
        }
    }
}
