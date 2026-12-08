#pragma pack(push,2)
#include <exec/types.h>
#include <exec/nodes.h>
#include <exec/lists.h>
#include <powerpc/powerpc.h>
#pragma pack(pop)

#include "../libfunc.h"
#include "../support.h"
#include "../../src/powerpc.h"

#define DFUNC(x) x

LONG L_SetNiceValue(struct PrivatePPCBase* PowerPCBase, struct TaskPPC* task, LONG nice)
{
    DFUNC(kprintf("[PPC] powerpc.library/SetNiceValue(%08x, %d)\n", task, nice));

    LONG oldNice = 0;

    if (task != NULL)
    {
        if (nice < -20)
        {
            nice = -20;
        }
        else if (nice > 20)
        {
            nice = 20;
        }

        L_LockTaskList(PowerPCBase);

        oldNice = task->tp_Nice;
        task->tp_Nice = nice;

        L_UnLockTaskList(PowerPCBase);
    }

    return oldNice;
}
