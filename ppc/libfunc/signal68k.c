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
#include <powerpc/powerpc_protos.h>
#pragma pack(pop)

#include "../support.h"
#include "../../src/constants.h"
#include "../../src/powerpc.h"

#define DFUNC(x) x

void L_Signal68K(struct PrivatePPCBase* PowerPCBase, struct Task* task, ULONG signals)
{
    struct PrivatePPCBase* privPowerPCBase = (struct PrivatePPCBase*)PowerPCBase;
    DFUNC(kprintf("[PPC] powerpc.library/mySignal68K(%08x, %08x)\n", task, signals));

    struct MsgFrame* myFrame = CreateMsgFramePPC(privPowerPCBase);

    myFrame->mf_Identifier = ID_SIG;
    myFrame->mf_Signals = signals;
    myFrame->mf_Arg[0] = (ULONG)task;

    SendMsgFramePPC(privPowerPCBase, myFrame);

    return;
}
