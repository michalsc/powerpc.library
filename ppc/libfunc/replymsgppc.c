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
#include <powerpc/portsPPC.h>
#pragma pack(pop)

#include "../libfunc.h"
#include "../support.h"
#include "../../src/powerpc.h"
#include "../../src/constants.h"

#define DFUNC(x) x

void L_ReplyMsgPPC(struct PrivatePPCBase* PowerPCBase, struct Message* message)
{
    DFUNC(kprintf("[PPC] powerpc.library/ReplyMsgPPC(%08x)\n", message));

    if (!(message->mn_ReplyPort))
    {
        message->mn_Node.ln_Type = NT_FREEMSG;
        return;
    }

    /*
     * EVERY REPLY IS NT_REPLYMSG, as WarpOS (powerpc.p:12645-12646) and
     * 17.13b (ppcfunctions.p:7808-7810) set it before branching. This set it
     * only for an NT_XMSG68K message, so an ordinary reply kept its type.
     * FIXES.md "#1 (THE 11:03 TABLE), MESSAGE PORTS FROM EXCEPTION
     * HANDLERS", part A, 1 Nov 2026.
     */
    UBYTE oldType = message->mn_Node.ln_Type;
    message->mn_Node.ln_Type = NT_REPLYMSG;

    if (oldType == NT_XMSG68K)
    {
        struct MsgFrame* myFrame = CreateMsgFramePPC(PowerPCBase);
        myFrame->mf_Arg[0] = (ULONG)message;
        myFrame->mf_Identifier = ID_RX68;
        SendMsgFramePPC(PowerPCBase, myFrame);
        return;
    }
    else
    {
        struct MsgPortPPC* myPort = (struct MsgPortPPC*)message->mn_ReplyPort;

        if (PowerPCBase->pp_ExceptionMode)
        {
            /*
             * FROM AN EXCEPTION HANDLER, as WarpOS's .exc (powerpc.p:12647-12650,
             * :12701-12713): onto the reply port's internal list, without its
             * semaphore. WarpOS takes this branch before its 68k-message test,
             * which would put an NT_XMESSAGE reply on a 68k port's list; here
             * the 68k branch above goes first, its frames taking no lock.
             * FIXES.md "#1 PART B DESIGNED", 1 Nov 2026.
             */
            L_AddTailPPC(PowerPCBase, &myPort->mp_IntMsg, (struct Node*)message);

            if ((myPort->mp_Port.mp_SigTask) && (!(myPort->mp_Port.mp_Flags & PF_ACTION)))
            {
                L_SignalPPC(PowerPCBase, myPort->mp_Port.mp_SigTask, (1 << myPort->mp_Port.mp_SigBit));
            }
            return;
        }

        L_ObtainSemaphorePPC(PowerPCBase, (struct SignalSemaphorePPC*)&myPort->mp_Semaphore);
        MergeIntMsgs(PowerPCBase, myPort);              //a handler's messages first, as WarpOS (powerpc.p:12672-12697)
        L_AddTailPPC(PowerPCBase, (struct List*)&myPort->mp_Port.mp_MsgList, (struct Node*)message);

        if ((myPort->mp_Port.mp_SigTask) && (!(myPort->mp_Port.mp_Flags & PF_ACTION)))
        {
            L_SignalPPC(PowerPCBase, myPort->mp_Port.mp_SigTask, (1 << myPort->mp_Port.mp_SigBit));
        }

        L_ReleaseSemaphorePPC(PowerPCBase, (struct SignalSemaphorePPC*)&myPort->mp_Semaphore);
    }
}
