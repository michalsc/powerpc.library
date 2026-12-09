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
#include <powerpc/semaphoresPPC.h>
#pragma pack(pop)

#include <stddef.h>

#include "../libfunc.h"
#include "../support.h"

#define DFUNC(x) x

void L_ObtainSemaphorePPC(struct PrivatePPCBase* PowerPCBase, struct SignalSemaphorePPC* SemaphorePPC)
{
    DFUNC(kprintf("[PPC] powerpc.library/ObtainSemaphorePPC(%08x)\n", SemaphorePPC));

    LockMutexPPC(&PowerPCBase->pp_Mutex);

    SemaphorePPC->ssppc_SS.ss_QueueCount += 1;

    struct TaskPPC* myTask = PowerPCBase->pp_ThisPPCProc;

    if ((SemaphorePPC->ssppc_SS.ss_QueueCount) && ((SemaphorePPC->ssppc_SS.ss_Owner != (struct Task*)myTask)))
    {
        struct SemWait myWait;
        myWait.sw_Task = myTask;
        myTask->tp_Task.tc_SigRecvd &= ~SIGF_SINGLE;

        L_AddTailPPC(PowerPCBase, (struct List*)&SemaphorePPC->ssppc_SS.ss_WaitQueue, (struct Node*)&myWait);

        FreeMutexPPC(&PowerPCBase->pp_Mutex);

        L_WaitPPC(PowerPCBase, SIGF_SINGLE);
    }
    else
    {
        SemaphorePPC->ssppc_SS.ss_Owner = (struct Task*)myTask;
        FreeMutexPPC(&PowerPCBase->pp_Mutex);
        SemaphorePPC->ssppc_SS.ss_NestCount += 1;
    }

    return;
}
