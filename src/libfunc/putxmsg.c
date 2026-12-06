#include <exec/types.h>
#include <common/compiler.h>
#include <proto/powerpc.h>

#include "../powerpc.h"
#include "../constants.h"
#include "../libfunc.h"
#include "../powerpc_private.h"

#define DFUNC(x) x

void L_PutXMsg(REGARG(struct MsgPort* MsgPortPPC, "a0"), REGARG(struct Message* message, "a1"), REGARG(struct PrivatePPCBase* PowerPCBase, "a6"))
{
    DFUNC(bug("[PPC] powerpc.library/PutXMsg(%08lx, %08lx)\n", (ULONG)MsgPortPPC, (ULONG)message));

    message->mn_Node.ln_Type = NT_XMSG68K;
    struct MsgFrame* myFrame = CreateMsgFrame(PowerPCBase);

    myFrame->mf_Message.mn_Node.ln_Type = NT_MESSAGE;
    myFrame->mf_Message.mn_Length = MSGLEN;
    myFrame->mf_Identifier = ID_XPPC;
    myFrame->mf_Arg[0] = (ULONG)MsgPortPPC;
    myFrame->mf_Arg[1] = (ULONG)message;

    SendMsgFrame(PowerPCBase, myFrame);
    return;
}
