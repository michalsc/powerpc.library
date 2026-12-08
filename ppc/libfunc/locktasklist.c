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

struct TaskPtr* L_LockTaskList(struct PrivatePPCBase* PowerPCBase)
{
    L_ObtainSemaphorePPC(PowerPCBase, (struct SignalSemaphorePPC*)&PowerPCBase->pp_SemTaskList);
    return ((struct TaskPtr*)PowerPCBase->pp_AllTasks.mlh_Head);
}
