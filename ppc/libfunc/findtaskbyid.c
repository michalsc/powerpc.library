#pragma pack(push,2)
#include <exec/types.h>
#include <exec/nodes.h>
#include <exec/lists.h>
#include <exec/memory.h>
#include <powerpc/powerpc.h>
#include <powerpc/tasksPPC.h>
#pragma pack(pop)

#include "../libfunc.h"
#include "../support.h"
#include "../../src/powerpc.h"
#include "../../src/constants.h"

#define DFUNC(x) x

struct TaskPPC* L_FindTaskByID(struct PrivatePPCBase* PowerPCBase, LONG id)
{
    DFUNC(kprintf("[PPC] powerpc.library/FindTaskByID(%d)\n", id));

    struct TaskPtr* myPtr = L_LockTaskList(PowerPCBase);
    struct TaskPPC* foundTask = NULL;

    while (myPtr->tptr_Node.ln_Succ)
    {
        struct TaskPPC* myTask = (struct TaskPPC*)myPtr->tptr_Task;
        if ((ULONG)id == myTask->tp_Id)
        {
            foundTask = myTask;
            break;
        }
        myPtr = (struct TaskPtr*)myPtr->tptr_Node.ln_Succ;
    }

    L_UnLockTaskList(PowerPCBase);

    return foundTask;
}
