#include <exec/types.h>
#include <powerpc/warpup_macros.h>

#include "libfunc.h"
#include "support.h"

#define D(x) x
#define DFUNC(x) x

#define UNDEFINED(name) \
    void L_##name(struct PPCBase*) { DFUNC(kprintf("[PPC] powerpc.library/" #name " NOT IMPLEMENTED!\n")); while(1); }

UNDEFINED(CreateTaskPPC)
UNDEFINED(DeleteTaskPPC)
UNDEFINED(FindTaskPPC)
UNDEFINED(SetTaskPriPPC)
UNDEFINED(SetCache)
UNDEFINED(SetExcHandler)
UNDEFINED(RemExcHandler)
UNDEFINED(SetHardware)
UNDEFINED(ModifyFPExc)
UNDEFINED(WaitTime)
UNDEFINED(ChangeStack)
UNDEFINED(LockTaskList)
UNDEFINED(UnLockTaskList)
UNDEFINED(SetExcMMU)
UNDEFINED(ClearExcMMU)
UNDEFINED(CreateMsgPortPPC)
UNDEFINED(DeleteMsgPortPPC)
UNDEFINED(AddPortPPC)
UNDEFINED(RemPortPPC)
UNDEFINED(FindPortPPC)
UNDEFINED(WaitPortPPC)
UNDEFINED(PutMsgPPC)
UNDEFINED(GetMsgPPC)
UNDEFINED(ReplyMsgPPC)
UNDEFINED(AllocXMsgPPC)
UNDEFINED(FreeXMsgPPC)
UNDEFINED(PutXMsgPPC)
UNDEFINED(SetReplyPortPPC)
UNDEFINED(SetScheduling)
UNDEFINED(FindTaskByID)
UNDEFINED(SetNiceValue)
UNDEFINED(TrySemaphorePPC)
UNDEFINED(AllocPrivateMem)
UNDEFINED(FreePrivateMem)
UNDEFINED(ResetPPC)
UNDEFINED(SetExceptPPC)
UNDEFINED(ObtainSemaphoreSharedPPC)
UNDEFINED(AttemptSemaphoreSharedPPC)
UNDEFINED(ProcurePPC)
UNDEFINED(VacatePPC)
UNDEFINED(RawDoFmtPPC)
UNDEFINED(PutPublicMsgPPC)
UNDEFINED(AddUniquePortPPC)
UNDEFINED(AddUniqueSemaphorePPC)
UNDEFINED(IsExceptionMode)
UNDEFINED(SystemStart)
UNDEFINED(EndTask)

const struct {
    WORD lvo;
    APTR function;
} patch[] = {
    { -300, L_Run68K },
    { -306, L_WaitFor68K },
    { -312, L_SPrintF },
    { -318, L_Run68KLowLevel },
    { -324, L_AllocVecPPC },
    { -330, L_FreeVecPPC },
    { -336, L_CreateTaskPPC },
    { -342, L_DeleteTaskPPC },
    { -348, L_FindTaskPPC },
    { -354, L_InitSemaphorePPC },
    { -360, L_FreeSemaphorePPC },
    { -366, L_AddSemaphorePPC },
    { -372, L_RemSemaphorePPC },
    { -378, L_ObtainSemaphorePPC },
    { -384, L_AttemptSemaphorePPC },
    { -390, L_ReleaseSemaphorePPC },
    { -396, L_FindSemaphorePPC },
    { -402, L_InsertPPC },
    { -408, L_AddHeadPPC },
    { -414, L_AddTailPPC },
    { -420, L_RemovePPC },
    { -426, L_RemHeadPPC },
    { -432, L_RemTailPPC },
    { -438, L_EnqueuePPC },
    { -444, L_FindNamePPC },
    { -450, L_FindTagItemPPC },
    { -456, L_GetTagDataPPC },
    { -462, L_NextTagItemPPC },
    { -468, L_AllocSignalPPC },
    { -474, L_FreeSignalPPC },
    { -480, L_SetSignalPPC },
    { -486, L_SignalPPC },
    { -492, L_WaitPPC },
    { -498, L_SetTaskPriPPC },
    { -504, L_Signal68K },
    { -510, L_SetCache },
    { -516, L_SetExcHandler },
    { -522, L_RemExcHandler },
    { -528, L_Super },
    { -534, L_User },
    { -540, L_SetHardware },
    { -546, L_ModifyFPExc },
    { -552, L_WaitTime },
    // { -558, L_ChangeStack },
    { -564, L_LockTaskList },
    { -570, L_UnLockTaskList },
    { -576, L_SetExcMMU },
    { -582, L_ClearExcMMU },
    { -588, L_ChangeMMU },
    { -594, L_GetInfo },
    { -600, L_CreateMsgPortPPC },
    { -606, L_DeleteMsgPortPPC },
    { -612, L_AddPortPPC },
    { -618, L_RemPortPPC },
    { -624, L_FindPortPPC },
    { -630, L_WaitPortPPC },
    { -636, L_PutMsgPPC },
    { -642, L_GetMsgPPC },
    { -648, L_ReplyMsgPPC },
    { -654, L_FreeAllMem },
    { -660, L_CopyMemPPC },
    { -666, L_AllocXMsgPPC },
    { -672, L_FreeXMsgPPC },
    { -678, L_PutXMsgPPC },
    { -684, L_GetSysTimePPC },
    { -690, L_AddTimePPC },
    { -696, L_SubTimePPC },
    { -702, L_CmpTimePPC },
    { -708, L_SetReplyPortPPC },
    { -714, L_SnoopTask },
    { -720, L_EndSnoopTask },
    { -726, L_GetHALInfo },
    { -732, L_SetScheduling },
    { -738, L_FindTaskByID },
    { -744, L_SetNiceValue },
    { -750, L_TrySemaphorePPC },
    { -756, L_AllocPrivateMem },
    { -762, L_FreePrivateMem },
    { -768, L_ResetPPC },
    { -774, L_NewListdPPC },
    { -780, L_SetExceptPPC },
    { -786, L_ObtainSemaphoreSharedPPC },
    { -792, L_AttemptSemaphoreSharedPPC },
    { -798, L_ProcurePPC },
    { -804, L_VacatePPC },
    { -810, L_CauseInterrupt },
    { -816, L_CreatePoolPPC },
    { -822, L_DeletePoolPPC },
    { -828, L_AllocPooledPPC },
    { -834, L_FreePooledPPC },
    { -840, L_RawDoFmtPPC },
    { -846, L_PutPublicMsgPPC },
    { -852, L_AddUniquePortPPC },
    { -858, L_AddUniqueSemaphorePPC },
    { -864, L_IsExceptionMode },
    { -870, L_SystemStart },
    { -876, L_StartTask },
    { -882, L_EndTask },

    { 0, NULL }
};

void PatchLVOTable(struct PPCBase *ppcbase)
{
    ULONG lvo = (ULONG)ppcbase;
    ULONG pos;

    D(kprintf("[PPC] Patching PowerPC Library base\n"));

    for (pos = 0; patch[pos].lvo; pos++) {
        *(APTR *)(lvo + patch[pos].lvo + 2) = patch[pos].function;
    }

    sync();

    D(kprintf("[PPC] Patched %d functions\n", pos));
}
