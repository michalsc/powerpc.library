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

