#pragma pack(push,2)
#include <exec/types.h>
#include <exec/nodes.h>
#include <exec/lists.h>
#include <powerpc/powerpc.h>
#include <powerpc/powerpc_protos.h>
#pragma pack(pop)

#include "../support.h"
#include "../../src/constants.h"
#include "../../src/powerpc.h"

#define DFUNC(x) x

void L_Signal68K(struct PrivatePPCBase* PowerPCBase, struct Task* task, ULONG signals)
{
    struct PrivatePPCBase* privPowerPCBase = (struct PrivatePPCBase*)PowerPCBase;
    DFUNC(kprintf("[PPC] powerpc.library/mySignal68K(%08x, %08x)\n", task, signals));

    struct MsgFrame* myFrame = CreateMsgFramePPC(privPowerPCBase);

    myFrame->mf_Identifier = ID_SIG;
    myFrame->mf_Signals = signals;
    myFrame->mf_Arg[0] = (ULONG)task;

    SendMsgFramePPC(privPowerPCBase, myFrame);

    return;
}
