#pragma pack(push,2)
#include <exec/types.h>
#include <exec/nodes.h>
#include <exec/memory.h>
#include <exec/lists.h>
#include <powerpc/powerpc.h>
#pragma pack(pop)

#include "../libfunc.h"
#include "../support.h"
#include "../../src/constants.h"

#define DFUNC(x) /* x */

void L_SetScheduling(struct PrivatePPCBase* PowerPCBase, struct TagItem* taglist)
{
    DFUNC(kprintf("[PPC] powerpc.library/SetScheduling(%08x)\n", taglist));

    struct TagItem* myTagItem;

    /*
     * T11, REVIEW-LIB.md: result is a LONG. 17.13b loads the argument and compares it with
     * cmpwi (ppcfunctions.p:8046-8056) and so does WarpOS (powerpc.p:13220-13229), so a negative
     * number is below 1 and gives 1. As a ULONG it read as a number above 20 and gave 20, a
     * ceiling twenty times too wide for a caller that passed -1 for none.
     */
    LONG result;

    if ((myTagItem = L_FindTagItemPPC(PowerPCBase, SCHED_REACTION, taglist)) != NULL)
    {
        result = myTagItem->ti_Data;
        if (result < 1)
        {
            result = 1;
        }
        else if (result > 20)
        {
            result = 20;
        }
        PowerPCBase->pp_LowActivityPri = (result * 1000);
    }
}
