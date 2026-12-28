/*
    Copyright © 2025-2026 Michal Schulz <michal.schulz@gmx.de>
    https://github.com/michalsc

    This Source Code Form is subject to the terms of the
    Mozilla Public License, v. 2.0. If a copy of the MPL was not distributed
    with this file, You can obtain one at http://mozilla.org/MPL/2.0/.
*/

#include <exec/types.h>
#include <exec/exec.h>
#include <exec/libraries.h>
#include <exec/nodes.h>
#include <exec/lists.h>
#include <common/compiler.h>
#include <powerpc/powerpc.h>

#include <hardware/intbits.h>

#include <proto/exec.h>
#include <proto/expansion.h>
#include <proto/devicetree.h>

#include "libstructs.h"
#include "powerpc.h"
#include "powerpc_private.h"
#include "support.h"
#include "process.h"
#include "constants.h"
#include "libfunc.h"

#define RESERVED_PPC    (APTR)0xcafebabe

struct PutCharData {
    int position;
    char buffer[256];
};

static void putch(REGARG(UBYTE data, "d0"), REGARG(struct PutCharData* chdata, "a3"))
{
    chdata->buffer[chdata->position++] = data;
    /*
        Emu68 prints the string up to its NUL. A full buffer is handed over one
        byte early and terminated, otherwise the output ran past the buffer into
        whatever followed it on the stack (garbage every 256 characters).
    */
    if (data == 0 || chdata->position == sizeof(chdata->buffer) - 1) {
        chdata->buffer[chdata->position] = 0;
        *(char**)0xbfff04 = chdata->buffer;
        chdata->position = 0;
    }

#if USE_RAWPUTCHAR
    asm volatile("move.l 4.w, a6; jsr -516(a6)"::"d"(data):"a6");
#endif
}

void kprintf(REGARG(const char * msg, "a0"), REGARG(void * args, "a1")) 
{
    struct ExecBase *SysBase = *(struct ExecBase **)4UL;
    struct PutCharData data;
    data.position = 0;
    RawDoFmt(msg, args, (APTR)putch, (APTR)&data);
}

ULONG L_Reserved()
{
    return 0;
}

struct Library * L_Open(REGARG(struct PPCBase * PowerPCBase, "a6"))
{
    if (PowerPCBase)
    {
        struct ExecBase *SysBase = PowerPCBase->PPC_SysLib;
        struct Task *thisTask = SysBase->ThisTask;
        
        thisTask->tc_Flags |= TF_PPC;

        PowerPCBase->PPC_LibNode.lib_OpenCnt++;
        PowerPCBase->PPC_LibNode.lib_Flags &= ~LIBF_DELEXP;
    }

    return &PowerPCBase->PPC_LibNode;
}

BPTR L_Expunge(REGARG(struct PPCBase * PowerPCBase, "a6"))
{
    struct PrivatePPCBase *PrivPPCBase = (struct PrivatePPCBase*)PowerPCBase;
    struct ExecBase *SysBase = PowerPCBase->PPC_SysLib;
    struct ExitHelperNode *ehn = NULL;

    /* Check if trashcan for helpers has items, if yes, delete them now */
    Forbid();
    while((ehn = (struct ExitHelperNode*)RemHead(&PrivPPCBase->pp_HelperCodeTrashcan)) != NULL)
    {
        FreeVec(ehn);
    }
    Permit();

    /* We cannot expunge, delete the DELEXP flag and return 0 */
    PowerPCBase->PPC_LibNode.lib_Flags &= ~LIBF_DELEXP;
    return 0;
}

BPTR L_Close(REGARG(struct PPCBase * PowerPCBase, "a6"))
{
    if (PowerPCBase->PPC_LibNode.lib_OpenCnt) {
        PowerPCBase->PPC_LibNode.lib_OpenCnt--;
    }

    if (PowerPCBase->PPC_LibNode.lib_OpenCnt == 0) {
        if (PowerPCBase->PPC_LibNode.lib_Flags & LIBF_DELEXP) {
            return L_Expunge(PowerPCBase);
        }
    }

    return 0;
}

ULONG L_ExtFunc()
{
    return 0;
}

static const APTR relFuncTable[TOTAL_FUNCS + 1] =
{
    // Library part
    L_Open,
    L_Close,
    L_Expunge,
    L_ExtFunc,

    // M68k functions
    L_RunPPC,
    L_WaitForPPC,
    L_GetCPU,
    L_PowerDebugMode,
    L_AllocVec32,
    L_FreeVec32,
    L_SPrintF68K,
    L_AllocXMsg,
    L_FreeXMsg,
    L_PutXMsg,
    L_GetPPCState,
    L_SetCache68K,
    L_CreatePPCTask,
    L_CausePPCInterrupt,

    // Reserved M68k functions
    L_Reserved,     // (APTR)myReserved,
    L_Reserved,     // (APTR)myReserved,
    L_Reserved,     // (APTR)myReserved,
    L_Reserved,     // (APTR)myReserved,
    L_Reserved,     // (APTR)myReserved,
    L_Reserved,     // (APTR)myReserved,
    L_Reserved,     // (APTR)myReserved,
    L_Reserved,     // (APTR)myReserved,
    L_Reserved,     // (APTR)myReserved,
    L_Reserved,     // (APTR)myReserved,
    L_Reserved,     // (APTR)myReserved,
    L_Reserved,     // (APTR)myReserved,
    L_Reserved,     // (APTR)myReserved,
    L_Reserved,     // (APTR)myReserved,
    L_Reserved,     // (APTR)myReserved,
    L_Reserved,     // (APTR)myReserved,
    L_Reserved,     // (APTR)myReserved,
    L_Reserved,     // (APTR)myReserved,
    L_Reserved,     // (APTR)myReserved,
    L_Reserved,     // (APTR)myReserved,
    L_Reserved,     // (APTR)myReserved,
    L_Reserved,     // (APTR)myReserved,
    L_Reserved,     // (APTR)myReserved,
    L_Reserved,     // (APTR)myReserved,
    L_Reserved,     // (APTR)myReserved,
    L_Reserved,     // (APTR)myReserved,
    L_Reserved,     // (APTR)myReserved,
    L_Reserved,     // (APTR)myReserved,
    L_Reserved,     // (APTR)myReserved,
    L_Reserved,     // (APTR)myReserved,
    L_Reserved,     // (APTR)myReserved,

    // PPC Functions, will be patched by PPC side on init
    RESERVED_PPC,   // (APTR)myRun68K,
    RESERVED_PPC,   // (APTR)myWaitFor68K,
    RESERVED_PPC,   // (APTR)mySPrintF,
    RESERVED_PPC,   // (APTR)myRun68KLowLevel,
    RESERVED_PPC,   // (APTR)myAllocVecPPC,
    RESERVED_PPC,   // (APTR)myFreeVecPPC,
    RESERVED_PPC,   // (APTR)myCreateTaskPPC,
    RESERVED_PPC,   // (APTR)myDeleteTaskPPC,
    RESERVED_PPC,   // (APTR)myFindTaskPPC,
    RESERVED_PPC,   // (APTR)myInitSemaphorePPC,
    RESERVED_PPC,   // (APTR)myFreeSemaphorePPC,
    RESERVED_PPC,   // (APTR)myAddSemaphorePPC,
    RESERVED_PPC,   // (APTR)myRemSemaphorePPC,
    RESERVED_PPC,   // (APTR)myObtainSemaphorePPC,
    RESERVED_PPC,   // (APTR)myAttemptSemaphorePPC,
    RESERVED_PPC,   // (APTR)myReleaseSemaphorePPC,
    RESERVED_PPC,   // (APTR)myFindSemaphorePPC,
    RESERVED_PPC,   // (APTR)myInsertPPC,
    RESERVED_PPC,   // (APTR)myAddHeadPPC,
    RESERVED_PPC,   // (APTR)myAddTailPPC,
    RESERVED_PPC,   // (APTR)myRemovePPC,
    RESERVED_PPC,   // (APTR)myRemHeadPPC,
    RESERVED_PPC,   // (APTR)myRemTailPPC,
    RESERVED_PPC,   // (APTR)myEnqueuePPC,
    RESERVED_PPC,   // (APTR)myFindNamePPC,
    RESERVED_PPC,   // (APTR)myFindTagItemPPC,
    RESERVED_PPC,   // (APTR)myGetTagDataPPC,
    RESERVED_PPC,   // (APTR)myNextTagItemPPC,
    RESERVED_PPC,   // (APTR)myAllocSignalPPC,
    RESERVED_PPC,   // (APTR)myFreeSignalPPC,
    RESERVED_PPC,   // (APTR)mySetSignalPPC,
    RESERVED_PPC,   // (APTR)mySignalPPC,
    RESERVED_PPC,   // (APTR)myWaitPPC,
    RESERVED_PPC,   // (APTR)mySetTaskPriPPC,
    RESERVED_PPC,   // (APTR)mySignal68K,
    RESERVED_PPC,   // (APTR)mySetCache,
    RESERVED_PPC,   // (APTR)mySetExcHandler,
    RESERVED_PPC,   // (APTR)myRemExcHandler,
    RESERVED_PPC,   // (APTR)mySuper,
    RESERVED_PPC,   // (APTR)myUser,
    RESERVED_PPC,   // (APTR)mySetHardware,
    RESERVED_PPC,   // (APTR)myModifyFPExc,
    RESERVED_PPC,   // (APTR)myWaitTime,
    RESERVED_PPC,   // (APTR)myChangeStack,
    RESERVED_PPC,   // (APTR)myLockTaskList,
    RESERVED_PPC,   // (APTR)myUnLockTaskList,
    RESERVED_PPC,   // (APTR)mySetExcMMU,
    RESERVED_PPC,   // (APTR)myClearExcMMU,
    RESERVED_PPC,   // (APTR)myChangeMMU,
    RESERVED_PPC,   // (APTR)myGetInfo,
    RESERVED_PPC,   // (APTR)myCreateMsgPortPPC,
    RESERVED_PPC,   // (APTR)myDeleteMsgPortPPC,
    RESERVED_PPC,   // (APTR)myAddPortPPC,
    RESERVED_PPC,   // (APTR)myRemPortPPC,
    RESERVED_PPC,   // (APTR)myFindPortPPC,
    RESERVED_PPC,   // (APTR)myWaitPortPPC,
    RESERVED_PPC,   // (APTR)myPutMsgPPC,
    RESERVED_PPC,   // (APTR)myGetMsgPPC,
    RESERVED_PPC,   // (APTR)myReplyMsgPPC,
    RESERVED_PPC,   // (APTR)myFreeAllMem,
    RESERVED_PPC,   // (APTR)myCopyMemPPC,
    RESERVED_PPC,   // (APTR)myAllocXMsgPPC,
    RESERVED_PPC,   // (APTR)myFreeXMsgPPC,
    RESERVED_PPC,   // (APTR)myPutXMsgPPC,
    RESERVED_PPC,   // (APTR)myGetSysTimePPC,
    RESERVED_PPC,   // (APTR)myAddTimePPC,
    RESERVED_PPC,   // (APTR)mySubTimePPC,
    RESERVED_PPC,   // (APTR)myCmpTimePPC,
    RESERVED_PPC,   // (APTR)mySetReplyPortPPC,
    RESERVED_PPC,   // (APTR)mySnoopTask,
    RESERVED_PPC,   // (APTR)myEndSnoopTask,
    RESERVED_PPC,   // (APTR)myGetHALInfo,
    RESERVED_PPC,   // (APTR)mySetScheduling,
    RESERVED_PPC,   // (APTR)myFindTaskByID,
    RESERVED_PPC,   // (APTR)mySetNiceValue,
    RESERVED_PPC,   // (APTR)myTrySemaphorePPC,
    RESERVED_PPC,   // (APTR)myAllocPrivateMem,
    RESERVED_PPC,   // (APTR)myFreePrivateMem,
    RESERVED_PPC,   // (APTR)myResetPPC,
    RESERVED_PPC,   // (APTR)myNewListPPC,
    RESERVED_PPC,   // (APTR)mySetExceptPPC,
    RESERVED_PPC,   // (APTR)myObtainSemaphoreSharedPPC,
    RESERVED_PPC,   // (APTR)myAttemptSemaphoreSharedPPC,
    RESERVED_PPC,   // (APTR)myProcurePPC,
    RESERVED_PPC,   // (APTR)myVacatePPC,
    RESERVED_PPC,   // (APTR)myCauseInterrupt,
    RESERVED_PPC,   // (APTR)myCreatePoolPPC,
    RESERVED_PPC,   // (APTR)myDeletePoolPPC,
    RESERVED_PPC,   // (APTR)myAllocPooledPPC,
    RESERVED_PPC,   // (APTR)myFreePooledPPC,
    RESERVED_PPC,   // (APTR)myRawDoFmtPPC,
    RESERVED_PPC,   // (APTR)myPutPublicMsgPPC,
    RESERVED_PPC,   // (APTR)myAddUniquePortPPC,
    RESERVED_PPC,   // (APTR)myAddUniqueSemaphorePPC,
    RESERVED_PPC,   // (APTR)myIsExceptionMode,

    RESERVED_PPC,   // (APTR)SystemStart,           //PRIVATE
    RESERVED_PPC,   // (APTR)StartTask,             //PRIVATE Should not be jumped to, just a holder for the address
    RESERVED_PPC,   // (APTR)EndTask,               //PRIVATE

    (APTR)-1
};

extern const char deviceName[];
extern const char deviceIdString[];

extern void trampoline();
asm(".text\n_trampoline: bsr.w _OnInterrupt\n\tcmp #0, d0\n\trts");

APTR Init(REGARG(struct ExecBase *SysBase, "a6"))
{
    struct PrivatePPCBase *PPCBase = NULL;
    struct ExpansionBase *ExpansionBase = NULL;
    struct CurrentBinding binding;
    APTR DeviceTreeBase;

    APTR base_pointer = NULL;
    
    /* Try to open devicetree.resource - if it fails, there is definitely no Emu68 */
    DeviceTreeBase = OpenResource("devicetree.resource");
    if (DeviceTreeBase == NULL) return NULL;

    bug("[PPC.m68k] powerpc.library init\n");

    /*  
        Open emu68 key, then find version property of it. If not found then either 
        emu68 key does not exist (impossible), or version property does not exist
        (too old emu68).
    */
    APTR emu68 = DT_OpenKey("/emu68");
    ULONG *emu68_ver = (ULONG*)DT_GetPropValue(DT_FindProperty(emu68, "version"));

    /* Property not found for reasons. Cannot continue now. */
    if (emu68_ver == NULL) return NULL;

    bug("[PPC.m68k] Emu68 version: %ld.%ld.%ld\n", emu68_ver[0], emu68_ver[1], emu68_ver[2]);

    ExpansionBase = (struct ExpansionBase *)OpenLibrary("expansion.library", 0);
    GetCurrentBinding(&binding, sizeof(binding));

    base_pointer = AllocMem(LIB_NEGSIZE + LIB_POSSIZE + 64, MEMF_PUBLIC | MEMF_CLEAR);

    bug("[PPC.m68k] base pointer %08lx\n", (ULONG)base_pointer);

    if (base_pointer)
    {
        /* Align base pointer (library base) to 64-byte boundary */
        ULONG aligned_base = ((ULONG)base_pointer + LIB_NEGSIZE + 63) & ~63;
        PPCBase = (struct PrivatePPCBase *)aligned_base;
        MakeFunctions(PPCBase, (APTR)relFuncTable, 0);

        bug("[PPC.m68k] Aligned PowerPC Base at %08lx\n", (ULONG)PPCBase);
        
        PPCBase->pp_Public.PPC_LibNode.lib_Node.ln_Type = NT_LIBRARY;
        PPCBase->pp_Public.PPC_LibNode.lib_Node.ln_Pri = PPC_PRIORITY;
        PPCBase->pp_Public.PPC_LibNode.lib_Node.ln_Name = (STRPTR)deviceName;

        PPCBase->pp_Public.PPC_LibNode.lib_NegSize = LIB_NEGSIZE;
        PPCBase->pp_Public.PPC_LibNode.lib_PosSize = LIB_POSSIZE;
        PPCBase->pp_Public.PPC_LibNode.lib_Version = PPC_VERSION;
        PPCBase->pp_Public.PPC_LibNode.lib_Revision = PPC_REVISION;
        PPCBase->pp_Public.PPC_LibNode.lib_IdString = (STRPTR)deviceIdString;

        PPCBase->pp_Public.PPC_SysLib = SysBase;

        PPCBase->pp_MirrorList.mlh_Head     = (struct MinNode*)&PPCBase->pp_MirrorList.mlh_Tail;
        PPCBase->pp_MirrorList.mlh_TailPred = (struct MinNode*)&PPCBase->pp_MirrorList.mlh_Head;

        struct Interrupt * inter = AllocMem(sizeof(struct Interrupt), MEMF_CLEAR);
        inter->is_Data = PPCBase;
        inter->is_Code = trampoline;
        inter->is_Node.ln_Pri = 127;
        inter->is_Node.ln_Name = "PowerPC Interrupt";

        AddIntServer(INTB_PORTS, inter);

        /*
            powerpc.library on Emu68 is in rom, SegList = 0 in that case
        */
        PPCBase->pp_Public.PPC_SegList = 0;

        SumLibrary((struct Library *)PPCBase);
        AddLibrary((struct Library *)PPCBase);

        start_powerpc_proc(PPCBase);
    }

    return PPCBase;
}
