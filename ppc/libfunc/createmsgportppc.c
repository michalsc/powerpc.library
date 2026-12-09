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
#include <exec/memory.h>
#include <powerpc/powerpc.h>
#include <powerpc/portsPPC.h>
#pragma pack(pop)

#include "../libfunc.h"
#include "../support.h"
#include "../../src/powerpc.h"
#include "../../src/constants.h"

#define DFUNC(x) x

struct MsgPortPPC* L_CreateMsgPortPPC(struct PrivatePPCBase* PowerPCBase)
{
    DFUNC(kprintf("[PPC] powerpc.library/CreateMsgPortPPC()\n"));

    struct MsgPortPPC* myPort;
    LONG signal, result;

    if ((myPort = AllocVec68K(PowerPCBase, sizeof(struct MsgPortPPC), MEMF_PUBLIC | MEMF_CLEAR)) != NULL)
    {
        signal = L_AllocSignalPPC(PowerPCBase, -1);
        if (signal != -1)
        {
            if ((result = L_InitSemaphorePPC(PowerPCBase, (struct SignalSemaphorePPC*)&myPort->mp_Semaphore)) != 0)
            {
                L_NewListPPC(PowerPCBase, (struct List*)&myPort->mp_IntMsg);
                L_NewListPPC(PowerPCBase, (struct List*)&myPort->mp_Port.mp_MsgList);
                myPort->mp_Port.mp_SigBit = signal;
                myPort->mp_Port.mp_SigTask = PowerPCBase->pp_ThisPPCProc;
                myPort->mp_Port.mp_Flags = PA_SIGNAL;
                myPort->mp_Port.mp_Node.ln_Type = NT_MSGPORTPPC;
            }
            else
            {
                L_FreeSignalPPC(PowerPCBase, signal);
                FreeVec68K(PowerPCBase, myPort);
                myPort = NULL;
            }
        }
        else
        {
            FreeVec68K(PowerPCBase, myPort);
            myPort = NULL;
        }
    }

    return myPort;
}
