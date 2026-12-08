#pragma pack(push,2)
#include <exec/types.h>
#include <utility/tagitem.h>
#include <powerpc/powerpc.h>
#pragma pack(pop)

#include "../libfunc.h"
#include "../support.h"
#include "../../src/powerpc.h"

#define DFUNC(x) x

void L_GetHALInfo(struct PrivatePPCBase *PowerPCBase, struct TagItem *tagList)
{
    DFUNC(kprintf("[PPC] powerpc.library/GetHALInfo(%08x)\n", tagList));

    struct TagItem *listPtr = tagList;
    struct TagItem *tagItem;

    while((tagItem = L_NextTagItemPPC(PowerPCBase, &listPtr)))
    {
        switch(tagItem->ti_Tag) {
            case HINFO_ALEXC_LOW: // fallthrough
            case HINFO_ALEXC_HIGH:
                tagItem->ti_Data = 0;
                break;
            default:
                DFUNC(kprintf("[PPC]  Don't know what to do with tag %08x\n", tagItem->ti_Tag));
                break;
        }
    }
}
