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

#include <common/compiler.h>
#include <exec/types.h>
#include <proto/exec.h>

#include "powerpc.h"
#include "xring.h"
#include "constants.h"

#include "msgframe.h"
#include "powerpc_private.h"

#undef D
#define D(x) /* x */

#ifndef DTRACE
#define DTRACE(x) /* x */   /* round-trip trace, see support.h */
#endif

/*
    Is this port still the port of a registered mirror? commonRemTask takes the
    entry off pp_MirrorList before it deletes the port, so a frame for a mirror
    that has just ended is not put into freed memory. Runs in the interrupt, so
    the list cannot change under the walk; Remove/AddHead keep it consistent in
    the forward direction at every step.
*/
static BOOL MirrorPortAlive(struct PrivatePPCBase *PPCBase, struct MsgPort *port)
{
    struct MirrorTask *currMir = (struct MirrorTask *)PPCBase->pp_MirrorList.mlh_Head;
    struct MirrorTask *nxtMir;

    while ((nxtMir = (struct MirrorTask *)currMir->mt_Node.mln_Succ) != NULL)
    {
        if (currMir->mt_Port == port)
            return TRUE;
        currMir = nxtMir;
    }

    return FALSE;
}

int OnInterrupt(REGARG(struct PrivatePPCBase *PPCBase, "a1"))
{
    struct ExecBase *SysBase = PPCBase->pp_Public.PPC_SysLib;
    struct MsgFrame *msgFrame = NULL;

    /* Check (and ack) whether the interrupt came from the PPC */
    if (xring_ack_ppc_irq())
    {
        /* Drain messages from the queue */
        while ((msgFrame = GetMsgFrame(PPCBase)) != NULL)
        {
            D(bug("[PPC] Processing MsgFrame @ %08lx with Identifier %08lx\n", (ULONG)msgFrame, msgFrame->mf_Identifier));

            switch (msgFrame->mf_Identifier)
            {
                case ID_T68K:
                case ID_END:
                case ID_FAIL:
                {
                    struct MsgPort* mirrorPort;
                    if ((mirrorPort = msgFrame->mf_MirrorPort) && !MirrorPortAlive(PPCBase, mirrorPort))
                    {
                        /* the mirror has ended and its port is gone or going: drop the frame */
                        FreeMsgFrame(PPCBase, msgFrame);
                    }
                    else if (mirrorPort)
                    {
                        if (msgFrame->mf_Identifier == ID_T68K)
                        {
                            /* assign, keeping the mirror's port bit -- as
                                * Sonnet's MsgT68k does from the same place,
                                * powerpc.s:2536; see functions68k.c */
                            struct Task* sigTask = mirrorPort->mp_SigTask;
                            sigTask->tc_SigAlloc = msgFrame->mf_Arg[0]
                                                    | (1 << (ULONG)mirrorPort->mp_SigBit);
                        }
                        PutMsg(mirrorPort, &msgFrame->mf_Message);
                    }
                    else
                    {
                        PutMsg(PPCBase->pp_MasterControl, &msgFrame->mf_Message);
                    }
                    break;
                }
                case ID_FPPC:
                {
                    struct MsgPort* replyPort = msgFrame->mf_Message.mn_ReplyPort;
                    /* assign, keeping the caller's port bit -- Sonnet's
                        * MsgFPPC, powerpc.s:2546 */
                    struct Task* sigTask = replyPort->mp_SigTask;
                    sigTask->tc_SigAlloc = msgFrame->mf_Arg[0]
                                            | (1 << (ULONG)replyPort->mp_SigBit);
                    ReplyMsg(&msgFrame->mf_Message);
                    break;
                }
                case ID_XMSG:
                {
                    struct MsgPort* xPort = (struct MsgPort*)msgFrame->mf_Arg[0];
                    struct Message* xMessage = (struct Message*)msgFrame->mf_Arg[1];
                    xMessage->mn_Node.ln_Name = (APTR)xMessage->mn_ReplyPort;
                    xMessage->mn_ReplyPort = PPCBase->pp_MasterControl;
                    FreeMsgFrame(PPCBase, msgFrame);
                    /*
                        * F6: THE RECEIVER SEES THE XMsg TYPE, NT_XMSGPPC, as on
                        * WarpOS, whose PutXMsg68K links the message without
                        * touching it (powerpc.s:6207-6212). exec's PutMsg sets
                        * NT_MESSAGE, so the type is put back before anyone sees
                        * the message: GortInt runs as an interrupt (libinit.c's
                        * server, and ZenInt's below), so no task or soft
                        * interrupt runs before it returns. myFreeXMsg
                        * (functions68k.c) reads it.
                        */
                    PutMsg(xPort, xMessage);
                    xMessage->mn_Node.ln_Type = NT_XMSGPPC;
                    break;
                }
                case ID_SIG:
                {
                    Signal((struct Task*)msgFrame->mf_Arg[0], msgFrame->mf_Signals);
                    FreeMsgFrame(PPCBase, msgFrame);
                    break;
                }
                case ID_RX68:
                {
                    struct Message* xMessage = (struct Message*)msgFrame->mf_Arg[0];
                    struct MsgPort* xPort = xMessage->mn_ReplyPort;
                    FreeMsgFrame(PPCBase, msgFrame);
                    PutMsg(xPort, xMessage);
                    break;
                }
                case ID_GETV:
                {
                    /*
                        The PPC waits on this frame for ID_DONE and frees it
                        itself. Storing ID_DONE hands the frame back, so it
                        is the last write here and the frame is not freed:
                        a free would overwrite ID_DONE with ID_FREE and put
                        the frame on free_to_ppc while the PPC still reads
                        mf_Arg[0]. The nop orders the result before ID_DONE.
                    */
                    msgFrame->mf_Arg[0] = *((ULONG*)(msgFrame->mf_Arg[1]));
                    __asm__ __volatile__("nop" ::: "memory");
                    msgFrame->mf_Identifier = ID_DONE;
                    break;
                }
                case ID_PUTW:
                {
                    *((ULONG*)(msgFrame->mf_Arg[1])) = msgFrame->mf_Arg[0];
                    /* store: the PPC does not wait for it, the frame goes home */
                    FreeMsgFrame(PPCBase, msgFrame);
                    break;
                }
                case ID_PUTH:
                {
                    *((USHORT*)(msgFrame->mf_Arg[1])) = (USHORT)msgFrame->mf_Arg[0];
                    /* store: the PPC does not wait for it, the frame goes home */
                    FreeMsgFrame(PPCBase, msgFrame);
                    break;
                }
                case ID_PUTB:
                {
                    *((UBYTE*)(msgFrame->mf_Arg[1])) = (UBYTE)msgFrame->mf_Arg[0];
                    /* store: the PPC does not wait for it, the frame goes home */
                    FreeMsgFrame(PPCBase, msgFrame);
                    break;
                }
                default:
                {
                    PutMsg(PPCBase->pp_MasterControl, (struct Message*)msgFrame);
                    break;
                }
            }
        }

        return 1;
    }
    return 0;
}
