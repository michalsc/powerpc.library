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

struct MsgPortPPC* L_CreateMsgPortPPC(struct PrivatePPCBase* PowerPCBase)
{
    DFUNC(kprintf("[PPC] powerpc.library/CreateMsgPortPPC()\n"));

    struct MsgPortPPC* myPort;
    LONG signal, result;

    if ((myPort = AllocVec68K(PowerPCBase, sizeof(struct MsgPortPPC), MEMF_PUBLIC | MEMF_CLEAR)) != NULL)
    {
        signal = L_AllocSignalPPC(PowerPCBase, -1);
        if (signal != -1)
        {
            if ((result = L_InitSemaphorePPC(PowerPCBase, (struct SignalSemaphorePPC*)&myPort->mp_Semaphore)) != 0)
            {
                L_NewListPPC(PowerPCBase, (struct List*)&myPort->mp_IntMsg);
                L_NewListPPC(PowerPCBase, (struct List*)&myPort->mp_Port.mp_MsgList);
                myPort->mp_Port.mp_SigBit = signal;
                myPort->mp_Port.mp_SigTask = PowerPCBase->pp_ThisPPCProc;
                myPort->mp_Port.mp_Flags = PA_SIGNAL;
                myPort->mp_Port.mp_Node.ln_Type = NT_MSGPORTPPC;
            }
            else
            {
                L_FreeSignalPPC(PowerPCBase, signal);
                FreeVec68K(PowerPCBase, myPort);
                myPort = NULL;
            }
        }
        else
        {
            FreeVec68K(PowerPCBase, myPort);
            myPort = NULL;
        }
    }

    return myPort;
}
