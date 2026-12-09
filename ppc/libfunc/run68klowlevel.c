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

#define DFUNC(x) x

ULONG L_Run68KLowLevel(struct PrivatePPCBase* PowerPCBase, ULONG Code, LONG Offset, 
                       ULONG a0, ULONG a1, ULONG d0, ULONG d1)
{
    struct PrivatePPCBase *PowerPCBasePrv = (struct PrivatePPCBase *)PowerPCBase;
    struct MsgFrame* myFrame = CreateMsgFramePPC(PowerPCBasePrv);

    myFrame->mf_Message.mn_Node.ln_Type = NT_MESSAGE;
    myFrame->mf_Message.mn_Length = sizeof(struct MsgFrame);
    myFrame->mf_Identifier = ID_LL68;
    myFrame->mf_PPCTask = PowerPCBasePrv->pp_ThisPPCProc;
    myFrame->mf_PPCArgs.PP_Regs[0] = Code;
    myFrame->mf_PPCArgs.PP_Regs[1] = Offset;
    myFrame->mf_PPCArgs.PP_Regs[2] = a0;
    myFrame->mf_PPCArgs.PP_Regs[3] = a1;
    myFrame->mf_PPCArgs.PP_Regs[4] = d0;
    myFrame->mf_PPCArgs.PP_Regs[5] = d1;
    myFrame->mf_Arg[0] = 0;
    myFrame->mf_Arg[1] = 0;
    myFrame->mf_Arg[2] = 0;

    SendMsgFramePPC(PowerPCBasePrv, myFrame);

    ULONG result = L_WaitFor68K(PowerPCBase, (struct PPCArgs*)&myFrame->mf_PPCArgs);

    return result;
}
