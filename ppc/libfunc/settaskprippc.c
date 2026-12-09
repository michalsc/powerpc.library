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
#include <powerpc/tasksPPC.h>
#pragma pack(pop)

#include "../libfunc.h"
#include "../support.h"
#include "../../src/powerpc.h"
#include "../../src/constants.h"

#define DFUNC(x) x

LONG L_SetTaskPriPPC(struct PrivatePPCBase* PowerPCBase, struct TaskPPC* task, LONG pri)
{
    DFUNC(kprintf("[PPC] powerpc.library/SetTaskPriPPC(%08x, %d)\n", task, pri));

    LockMutexPPC(&PowerPCBase->pp_Mutex);

    LONG oldPri = task->tp_Task.tc_Node.ln_Pri;
    task->tp_Task.tc_Node.ln_Pri = (BYTE)pri;

    if (PowerPCBase->pp_ThisPPCProc != task)
    {
        if((task->tp_Task.tc_State != TS_REMOVED) && (task->tp_Task.tc_State != TS_WAIT))
        {
            L_RemovePPC(PowerPCBase, (struct Node*)task);
            task->tp_Task.tc_State = TS_READY;
            InsertOnPri(PowerPCBase, (struct List*)&PowerPCBase->pp_ReadyTasks, task);
            if(task == (struct TaskPPC*)PowerPCBase->pp_ReadyTasks.mlh_Head)
            {
                FreeMutexPPC(&PowerPCBase->pp_Mutex);
                CauseDECInterrupt(PowerPCBase);
            }
            else
            {
                FreeMutexPPC(&PowerPCBase->pp_Mutex);
            }
        }
        else
        {
            FreeMutexPPC(&PowerPCBase->pp_Mutex);
        }
    }
    else
    {
        FreeMutexPPC(&PowerPCBase->pp_Mutex);
        CauseDECInterrupt(PowerPCBase);
    }

    return oldPri;
}

