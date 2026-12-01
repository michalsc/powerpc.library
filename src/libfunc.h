#ifndef _LIBFUNC_H
#define _LIBFUNC_H

#include <exec/types.h>
#include <dos/dos.h>
#include <common/compiler.h>

#include "powerpc.h"

#define _LVOSetHardware         -540
#define _LVOCreateTaskPPC       -336
#define _LVOFreeXMsgPPC         -672    //F6: "lwz r0,-670(r3)", ppc-warpos inline/powerpc_protos.h:198, the entry's address word at LVO+2
#define _LVOLoadSeg             -150
#define _LVONewLoadSeg          -768
#define _LVOAllocMem            -198
#define _LVOAddTask             -282
#define _LVORemTask             -288

struct Library* L_Open(REGARG(struct PPCBase * PowerPCBase, "a6"));
BPTR            L_Close(REGARG(struct PPCBase * PowerPCBase, "a6"));
BPTR            L_Expunge(REGARG(struct PPCBase * PowerPCBase, "a6"));
ULONG           L_ExtFunc();
LONG            L_RunPPC(REGARG(struct PPCArgs* PPStruct, "a0"), REGARG(struct PrivatePPCBase* PowerPCBase, "a6"));
LONG            L_WaitForPPC(REGARG(struct PPCArgs* PPStruct, "a0"), REGARG(struct PrivatePPCBase* PowerPCBase, "a6"));
ULONG           L_GetCPU(REGARG(struct PrivatePPCBase* PowerPCBase, "a6"));
void            L_PowerDebugMode(REGARG(ULONG debuglevel, "d0"), REGARG(struct PrivatePPCBase* PowerPCBase, "a6"));
APTR            L_AllocVec32(REGARG(ULONG bytesize, "d0"), REGARG(ULONG attributes, "d1"), REGARG(struct PrivatePPCBase * PPCBase, "a6"));
void            L_FreeVec32(REGARG(APTR buffer, "a1"), REGARG(struct PrivatePPCBase *PPCBase, "a6"));
void            L_SPrintF68K(REGARG(STRPTR Formatstring, "a0"), REGARG(APTR values, "a1"), REGARG(struct PrivatePPCBase* PowerPCBase, "a6"));
struct Message* L_AllocXMsg(REGARG(ULONG bodysize, "d0"), REGARG(struct MsgPort* replyport, "a0"), REGARG(struct PPCBase* PowerPCBase, "a6"));
void            L_FreeXMsg(REGARG(struct Message * myXMsg, "a0"), REGARG(struct PrivatePPCBase *PPCBase, "a6"));
void            L_PutXMsg(REGARG(struct MsgPort* MsgPortPPC, "a0"), REGARG(struct Message* message, "a1"), REGARG(struct PrivatePPCBase* PowerPCBase, "a6"));
ULONG           L_GetPPCState(REGARG(struct PrivatePPCBase* PowerPCBase, "a6"));
struct TaskPPC* L_CreatePPCTask(REGARG(struct TagItem* TagItems, "a0"), REGARG(struct PrivatePPCBase* PowerPCBase, "a6"));
void            L_SetCache68K(REGARG(ULONG cacheflags, "d0"), REGARG(APTR start, "a0"), REGARG(ULONG length, "d1"), REGARG(struct PPCBase* PowerPCBase, "a6"));
void            L_CausePPCInterrupt(REGARG(struct PrivatePPCBase* PowerPCBase, "a6"));

#if 0

    L_Reserved,     // (APTR)mySetCache68K,
    L_Reserved,     // (APTR)myCreatePPCTask,
#endif

#endif /* _LIBFUNC_H */
