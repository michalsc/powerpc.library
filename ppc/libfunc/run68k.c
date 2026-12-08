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

LONG L_Run68K(struct PrivatePPCBase * PowerPCBase, struct PPCArgs* PPStruct)
{
    DFUNC(kprintf("[PPC] powerpc.library/Run68K(%08x)\n", PPStruct));

    #if 0
    if (PPStruct->PP_Offset)
    {
        if ((PPStruct->PP_Code) && (PPStruct->PP_Code == PowerPCBase->pp_UtilityBase) && (PPStruct->PP_Offset == _LVOStricmp))
        {
            PPStruct->PP_Regs[0] = (ULONG)StricmpPPC((STRPTR)PPStruct->PP_Regs[8], (STRPTR)PPStruct->PP_Regs[9]);
            return PPERR_SUCCESS;
        }
    }
    #endif

    if (!(PPStruct->PP_Code))
    {
        return PPERR_MISCERR;
    }
    if (PowerPCBase->pp_ThisPPCProc->tp_Flags & TASKPPCF_ASYNC68K)
    {
        return PPERR_ASYNCERR;
    }

    PowerPCBase->pp_NumRun68k += 1;

    struct MsgFrame* myFrame = CreateMsgFramePPC(PowerPCBase);

    L_CopyMemPPC(PowerPCBase, (APTR)PPStruct, (APTR)&myFrame->mf_PPCArgs, sizeof(struct PPCArgs));

    struct PrivateTask* privTask = (struct PrivateTask*)PowerPCBase->pp_ThisPPCProc;
    struct TaskPPC* myTask = PowerPCBase->pp_ThisPPCProc;

    myFrame->mf_Identifier = ID_T68K;
    myFrame->mf_PPCTask = (struct TaskPPC*)myTask;
    myFrame->mf_MirrorPort = privTask->pt_MirrorPort;
    myFrame->mf_Arg[0] = myTask->tp_Task.tc_SigAlloc;
    myFrame->mf_Arg[1] = 0;
    myFrame->mf_Arg[2] = 0;

    LockMutexPPC(&PowerPCBase->pp_Mutex);

    myFrame->mf_Signals = myTask->tp_Task.tc_SigRecvd & ~0xfff;
    myTask->tp_Task.tc_SigRecvd &= 0xfff;

    FreeMutexPPC(&PowerPCBase->pp_Mutex);

    myFrame->mf_Message.mn_Node.ln_Type = NT_MESSAGE;
    myFrame->mf_Message.mn_Length = sizeof(struct MsgFrame);

    SendMsgFramePPC(PowerPCBase, myFrame);

    if (PPStruct->PP_Flags & PPF_ASYNC)
    {
        myTask->tp_Flags |= TASKPPCF_ASYNC68K;      //Q1: out until WaitFor68K
        return PPERR_SUCCESS;
    }

    L_WaitFor68K(PowerPCBase, PPStruct);

    return PPERR_SUCCESS;
}
