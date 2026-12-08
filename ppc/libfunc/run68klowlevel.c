#pragma pack(push,2)
#include <exec/types.h>
#include <exec/nodes.h>
#include <exec/lists.h>
#include <powerpc/powerpc.h>
#pragma pack(pop)

#include <stddef.h>

#include "../libfunc.h"
#include "../support.h"
#include "../../src/powerpc.h"
#include "../../src/msgframe.h"
#include "../../src/constants.h"

#define DFUNC(x) x

ULONG L_Run68KLowLevel(struct PrivatePPCBase* PowerPCBase, ULONG Code, LONG Offset, 
                       ULONG a0, ULONG a1, ULONG d0, ULONG d1)
{
    struct PrivatePPCBase *PowerPCBasePrv = (struct PrivatePPCBase *)PowerPCBase;
    struct MsgFrame* myFrame = CreateMsgFramePPC(PowerPCBasePrv);

    myFrame->mf_Message.mn_Node.ln_Type = NT_MESSAGE;
    myFrame->mf_Message.mn_Length = sizeof(struct MsgFrame);
    myFrame->mf_Identifier = ID_LL68;
    myFrame->mf_PPCTask = PowerPCBasePrv->pp_ThisPPCProc;
    myFrame->mf_PPCArgs.PP_Regs[0] = Code;
    myFrame->mf_PPCArgs.PP_Regs[1] = Offset;
    myFrame->mf_PPCArgs.PP_Regs[2] = a0;
    myFrame->mf_PPCArgs.PP_Regs[3] = a1;
    myFrame->mf_PPCArgs.PP_Regs[4] = d0;
    myFrame->mf_PPCArgs.PP_Regs[5] = d1;
    myFrame->mf_Arg[0] = 0;
    myFrame->mf_Arg[1] = 0;
    myFrame->mf_Arg[2] = 0;

    SendMsgFramePPC(PowerPCBasePrv, myFrame);

    ULONG result = L_WaitFor68K(PowerPCBase, (struct PPCArgs*)&myFrame->mf_PPCArgs);

    return result;
}
