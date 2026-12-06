#pragma pack(push,2)
#include <exec/types.h>
#include <exec/nodes.h>
#include <exec/lists.h>
#include <powerpc/powerpc.h>
#include <powerpc/powerpc_protos.h>
#pragma pack(pop)

#include <stddef.h>

#include "../support.h"
#include "../../src/powerpc.h"
#include "../../src/msgframe.h"
#include "../../src/constants.h"

#define DFUNC(x) x

LONG L_Run68K(struct PPCBase *, struct PPCArgs* PPStruct)
{
    DFUNC(kprintf("[PPC] powerpc.library/Run68K(%08x) NOT IMPLEMENTED!\n", PPStruct));
    while(1);
#if 0
    if (PPStruct->PP_Offset)
    {
        if ((PPStruct->PP_Code) && (PPStruct->PP_Code == PowerPCBase->pp_UtilityBase) && (PPStruct->PP_Offset == _LVOStricmp))
        {
            PPStruct->PP_Regs[0] = (ULONG)StricmpPPC((STRPTR)PPStruct->PP_Regs[8], (STRPTR)PPStruct->PP_Regs[9]);
            return PPERR_SUCCESS;
        }
    }

    /*
        * NO CALLER IS KILLED HERE, AND AN ASYNC CALL IS RUN -- Q1 (REVIEW-LIB.md).
        * Both tests below were HaltError, which removed the calling task.
        * - A NULL PP_Code returns PPERR_MISCERR, as 17.13b (ppcfunctions.p:
        *   3675-3678). WarpOS does not test it.
        * - PPF_ASYNC is run as WarpOS runs it (powerpc.p:16218-16251): the call
        *   is sent and Run68K returns PPERR_SUCCESS at once; WaitFor68K collects
        *   the reply (myWaitFor68KLVO, below). Another Run68K while one is out
        *   returns PPERR_ASYNCERR, as WarpOS's .asyncerr. PP_Flags' other bits
        *   are ignored, as WarpOS tests PPP_ASYNC only.
        */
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

    CopyMemPPC((APTR)PPStruct, (APTR)&myFrame->mf_PPCArgs, sizeof(struct PPCArgs));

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

    if (PowerPCBase->pp_PowerPCBase.PPC_SysLib == PPStruct->PP_Code)
    {
        if((PPStruct->PP_Offset == _LVOAllocMem) || (PPStruct->PP_Offset == _LVOAllocVec))
        {
            if(!(PPStruct->PP_Regs[1] & MEMF_CHIP))
            {
                myFrame->mf_PPCArgs.PP_Regs[1] |= MEMF_PPC;
            }
        }
    }

    SendMsgFramePPC(PowerPCBase, myFrame);

    if (PPStruct->PP_Flags & PPF_ASYNC)
    {
        myTask->tp_Flags |= TASKPPCF_ASYNC68K;      //Q1: out until WaitFor68K
        return PPERR_SUCCESS;
    }

    myWaitFor68K(PowerPCBase, PPStruct);

    args.db_Arg[0] = PPStruct->PP_Regs[0];
    printDebug(PowerPCBase, (struct DebugArgs*)&args);

    return PPERR_SUCCESS;
#endif
}
