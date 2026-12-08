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

struct TaskPPC* L_FindTaskPPC(struct PrivatePPCBase* PowerPCBase, STRPTR name)
{
    DFUNC(kprintf("[PPC] powerpc.library/FindTaskPPC('%s')\n", name));

    if(!(name))
    {
        return PowerPCBase->pp_ThisPPCProc;
    }

    L_ObtainSemaphorePPC(PowerPCBase, (struct SignalSemaphorePPC*)&PowerPCBase->pp_SemTaskList);

    struct TaskPPC* fndTask;
    struct TaskPtr* taskPtr = (struct TaskPtr*)L_FindNamePPC(PowerPCBase, (struct List*)&PowerPCBase->pp_AllTasks, name);
    if (taskPtr)
    {
        fndTask = taskPtr->tptr_Task;
    }
    else
    {
        fndTask = NULL;
    }
    L_ReleaseSemaphorePPC(PowerPCBase, (struct SignalSemaphorePPC*)&PowerPCBase->pp_SemTaskList);

    return fndTask;
}
