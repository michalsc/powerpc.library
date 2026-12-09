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

#include "../src/msgframe.h"
#include "../src/constants.h"
#include "kernel.h"

struct MsgFrame* CreateMsgFramePPC(struct PrivatePPCBase* PowerPCBase)
{
    struct SysCall sc;
    sc.sc_Function = SC_CREATEMSG;

    ULONG msgFrame = CallKernel(PowerPCBase, &sc);

    if (msgFrame)
    {
        ULONG clearFrame = msgFrame;
        for (unsigned int i=0; i<sizeof(struct MsgFrame); i+=4)
        {
            *((ULONG*)(clearFrame)) = 0;
            clearFrame += 4;
        }
    }

    return (struct MsgFrame*)msgFrame;
}

struct MsgFrame* GetMsgFramePPC(struct PrivatePPCBase* PowerPCBase)
{
    struct SysCall sc;
    sc.sc_Function = SC_GETMSG;

    ULONG msgFrame = CallKernel(PowerPCBase, &sc);

    return (struct MsgFrame*)msgFrame;
}

void SendMsgFramePPC(struct PrivatePPCBase* PowerPCBase, struct MsgFrame* msgFrame)
{
    struct SysCall sc;
    sc.sc_Function = SC_SENDMSG;
    sc.sc_Arg[0] = (ULONG)msgFrame;

    CallKernel(PowerPCBase, &sc);

    return;
}

void FreeMsgFramePPC(struct PrivatePPCBase* PowerPCBase, struct MsgFrame* msgFrame)
{
    struct SysCall sc;
    sc.sc_Function = SC_FREEMSG;
    sc.sc_Arg[0] = (ULONG)msgFrame;
    
    CallKernel(PowerPCBase, &sc);

    return;
}