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

struct Message* L_AllocXMsgPPC(struct PrivatePPCBase* PowerPCBase, ULONG length, struct MsgPortPPC* port)
{
    DFUNC(kprintf("[PPC] powerpc.library/AllocXMsgPPC(%d, %08x)\n", length, port));

    length = (length + sizeof(struct Message) + 31) & -32;

    struct Message* myXMessage;

    if ((myXMessage = L_AllocVecPPC(PowerPCBase, length, MEMF_PUBLIC | MEMF_CLEAR, 32L)) != NULL)
    {
        myXMessage->mn_ReplyPort = (struct MsgPort*)port;
        myXMessage->mn_Length = length;
    }

    return myXMessage;
}
