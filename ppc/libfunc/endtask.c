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

void L_EndTask(void)
{
    ULONG key = L_Super(NULL);
    struct PrivatePPCBase* PowerPCBase = (struct PrivatePPCBase*)getBASE();
    L_User(PowerPCBase, key);
    L_DeleteTaskPPC(PowerPCBase, NULL);
}
