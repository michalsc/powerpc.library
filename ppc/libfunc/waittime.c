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

ULONG L_WaitTime(struct PrivatePPCBase* PowerPCBase, ULONG signals, ULONG time)
{
    DFUNC(kprintf("[PPC] powerpc.library/WaitTime(%08x, %d)\n", signals, time));

    struct UInt64 myInt64;
    struct WaitTime myWait;
    ULONG value1, value2, counter, tbu, tbl, recvdsig;

    L_ObtainSemaphorePPC(PowerPCBase, (struct SignalSemaphorePPC*)&PowerPCBase->pp_SemWaitList);

    PowerPCBase->pp_FlagWait++;

    value2 = 60000000;

    mulInt64((struct UInt64*)&myInt64, PowerPCBase->pp_BusClock, value2);
    value1 = Calculator(myInt64.ui_High, myInt64.ui_Low, 4000000);            //Magic

    counter = time / value2;
    value2 = counter * value2;
    value2 = time - value2;

    mulInt64((struct UInt64*)&myInt64, PowerPCBase->pp_BusClock, value2);
    value2 = Calculator(myInt64.ui_High, myInt64.ui_Low, 4000000);            //Magic

    while (1)
    {
        tbu = getTBU();
        tbl = getTBL();
        if (tbu == getTBU())
        {
            break;
        }
    }

    FinalCalc(counter, tbu, tbl, value1, value2, (struct WaitTime*)&myWait);  //Magic

    myWait.wt_Task = PowerPCBase->pp_ThisPPCProc;
    myWait.wt_Node.ln_Pri = 0;
    myWait.wt_Node.ln_Type = NT_UNKNOWN;
    myWait.wt_Node.ln_Name = PowerPCBase->pp_ThisPPCProc->tp_Task.tc_Node.ln_Name;

    L_AddHeadPPC(PowerPCBase, (struct List*)&PowerPCBase->pp_WaitTime, (struct Node*)&myWait);

    PowerPCBase->pp_FlagWait--;

    L_ReleaseSemaphorePPC(PowerPCBase, (struct SignalSemaphorePPC*)&PowerPCBase->pp_SemWaitList);

    recvdsig = L_WaitPPC(PowerPCBase, signals | SIGF_WAIT);

    LockMutexPPC(&PowerPCBase->pp_Mutex);

    /* inside the mutex: these two are not serialised by pp_SemWaitList the
     * way the pair above is, and a lost decrement would disable the sweep
     * permanently -- the very symptom being chased */
    PowerPCBase->pp_FlagWait++;

    if (!((PowerPCBase->pp_ThisPPCProc->tp_Task.tc_SigRecvd | recvdsig) & SIGF_WAIT))
    {
        L_RemovePPC(PowerPCBase, (struct Node*)&myWait);
    }
    else
    {
        PowerPCBase->pp_ThisPPCProc->tp_Task.tc_SigRecvd &= ~SIGF_WAIT;
    }

    PowerPCBase->pp_FlagWait--;

    FreeMutexPPC(&PowerPCBase->pp_Mutex);

    recvdsig &= ~SIGF_WAIT;

    return recvdsig;
}
