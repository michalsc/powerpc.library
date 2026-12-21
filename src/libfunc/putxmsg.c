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
#include <proto/powerpc.h>

#include "../support.h"
#include "../powerpc.h"
#include "../constants.h"
#include "../libfunc.h"
#include "../powerpc_private.h"

void L_PutXMsg(REGARG(struct MsgPort* MsgPortPPC, "a0"), REGARG(struct Message* message, "a1"), REGARG(struct PrivatePPCBase* PowerPCBase, "a6"))
{
    DFUNC(bug("[PPC] powerpc.library/PutXMsg(%08lx, %08lx)\n", (ULONG)MsgPortPPC, (ULONG)message));

    message->mn_Node.ln_Type = NT_XMSG68K;
    struct MsgFrame* myFrame = CreateMsgFrame(PowerPCBase);

    myFrame->mf_Message.mn_Node.ln_Type = NT_MESSAGE;
    myFrame->mf_Message.mn_Length = MSGLEN;
    myFrame->mf_Identifier = ID_XPPC;
    myFrame->mf_Arg[0] = (ULONG)MsgPortPPC;
    myFrame->mf_Arg[1] = (ULONG)message;

    SendMsgFrame(PowerPCBase, myFrame);
    return;
}
