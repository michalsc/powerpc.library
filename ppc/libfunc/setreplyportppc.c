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

struct MsgPortPPC* L_SetReplyPortPPC(struct PrivatePPCBase*, struct Message* message, struct MsgPortPPC* port)
{
    DFUNC(kprintf("[PPC] powerpc.library/SetReplyPortPPC(%08x, %08x)", message, port));

    struct MsgPortPPC* oldPort = (struct MsgPortPPC*)message->mn_ReplyPort;
    message->mn_ReplyPort = (struct MsgPort*)port;

    return oldPort;
}
