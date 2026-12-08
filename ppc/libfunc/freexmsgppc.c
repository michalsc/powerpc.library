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

void L_FreeXMsgPPC(struct PrivatePPCBase* PowerPCBase, struct Message* message)
{
    DFUNC(kprintf("[PPC] powerpc.library/FreeXMsgPPC(%08x)\n", message));

    /*
     * F6: EACH SIDE'S XMsg IS FREED ITS OWN WAY. A PPC XMsg is an AllocVecPPC
     * block, with MAGIC_COOKIE at msg-16 (myAllocVecPPC); a 68k one is
     * AllocXMsg's AllocVec32 block, with the 68k pointer at msg-4, where
     * myFreeVecPPC found no cookie and halted. A block without the cookie is
     * now freed by FreeVec68K, which is FreeVec32 by Run68K (supportppc.c).
     * WarpOS hands a 68k XMsg to the 68k's FreeXMsg (powerpc.p:12951-12958),
     * telling it by the type; the cookie is read here instead, as a reply
     * changes the type. 17.13b called FreeVecPPC only
     * (ppcfunctions.p:1706-1711).
     */
    if (message)
    {
        if (((ULONG*)message)[-4] == MAGIC_COOKIE)
        {
            L_FreeVecPPC(PowerPCBase, message);
        }
        else
        {
            FreeVec68K(PowerPCBase, message);
        }
    }
}
