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

void L_PutXMsgPPC(struct PrivatePPCBase* PowerPCBase, struct MsgPort* port, struct Message* message)
{
    DFUNC(kprintf("[PPC] powerpc.library/PutXMsgPPC(%08x, %08x)\n", port, message));

    message->mn_Node.ln_Type = NT_XMSGPPC;

    struct MsgFrame* myFrame = CreateMsgFramePPC(PowerPCBase);

    myFrame->mf_Identifier = ID_XMSG;
    myFrame->mf_Arg[0] = (ULONG)port;
    myFrame->mf_Arg[1] = (ULONG)message;
    myFrame->mf_Message.mn_Node.ln_Type = NT_MESSAGE;

    SendMsgFramePPC(PowerPCBase, myFrame);
}
