// Copyright (c) 2019-2021, 2024, 2026 Dennis van der Boon
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.

#ifndef _234234_POWERPC_H
#define _234234_POWERPC_H

#include <exec/lists.h>
#include <powerpc/powerpc.h>

#include "libstructs.h"
#include "msgframe.h"

#define PPC_PRIORITY     0

/*
    PPC_VERSION and PPC_REVISION come from project(powerpc VERSION major.minor) in
    CMakeLists.txt, like the $VER string (cmake/verstring.cmake). Only the m68k side
    uses them (RomTag, lib_Version, lib_Revision); the PPC ROM is built without.
*/
#if defined(__mc68000__) && (!defined(PPC_VERSION) || !defined(PPC_REVISION))
#error "PPC_VERSION and PPC_REVISION must be set by the build (CMakeLists.txt)"
#endif

/* Crash report, written by the PPC kernel, printed and released by the m68k side */
struct PPCCrashInfo {
    volatile ULONG      ci_Busy;        /* PPC sets it when filled, m68k clears it after printing */
    ULONG               ci_Task;        /* struct TaskPPC * */
    ULONG               ci_TaskName;
    ULONG               ci_ExcNum;      /* vector >> 8 */
    struct EXCContext   ci_Context;     /* SRR0, SRR1, DAR, DSISR, CR, CTR, LR, XER, FPSCR, GPR[32], FPR[32] */
};

struct PrivatePPCBase {
    struct PPCBase      pp_Public;
    struct MinList      pp_MirrorList;

    /* Replaced exec functions */
    APTR                pp_OldRemTask;
    APTR                pp_OldAddTask;
    APTR                pp_OldLoadSeg;
    APTR                pp_OldNewLoadSeg;

    struct MinList      pp_HelperCodeRunning;
    struct MinList      pp_HelperCodeTrashcan;

    /* main process */
    struct Process *    pp_MasterProcess;
    struct MsgPort*     pp_MasterControl;

    ULONG               pp_CPUSpeed;
    ULONG               pp_CPUInfo;
    UBYTE*              pp_LowerLimit;
    UBYTE*              pp_UpperLimit;

    /* Task management */
    struct TaskPPC*     pp_ThisPPCProc;
    struct TaskPPC*     pp_TaskExcept;

    const ULONG*        pp_NICETable;

    struct MinList      pp_WaitingTasks;
    struct MinList      pp_ReadyTasks;
    struct MinList      pp_NewTasks;
    struct MinList      pp_RemovedTasks;
    struct MinList      pp_AllTasks;
    struct MinList      pp_Snoop;
    struct MinList      pp_Semaphores;
    struct MinList      pp_RemovedExc;
    struct MinList      pp_ReadyExc;
    struct MinList      pp_InstalledExc;
    struct MinList      pp_ExcInterrupt;
    struct MinList      pp_ExcIABR;
    struct MinList      pp_ExcPerfMon;
    struct MinList      pp_ExcTrace;
    struct MinList      pp_ExcSystemCall;
    struct MinList      pp_ExcDecrementer;
    struct MinList      pp_ExcFPUn;
    struct MinList      pp_ExcProgram;
    struct MinList      pp_ExcAlign;
    struct MinList      pp_ExcIAccess;
    struct MinList      pp_ExcDAccess;
    struct MinList      pp_ExcMCheck;
    struct MinList      pp_ExcSysMan;
    struct MinList      pp_ExcTherMan;
    struct MinList      pp_WaitTime;
    struct MinList      pp_Ports;
    struct MinList      pp_MsgQueue;
    struct LibSema      pp_SemWaitList;
    struct LibSema      pp_SemTaskList;
    struct LibSema      pp_SemSemList;
    struct LibSema      pp_SemPortList;
    struct LibSema      pp_SemSnoopList;
    struct LibSema      pp_SemMemory;

    LONG                pp_LowActivityPri;
    ULONG               pp_IdSysTasks;
    ULONG               pp_IdUsrTasks;
    volatile ULONG      pp_Mutex;

    UBYTE               pp_FlagReschedule;      //read by CPUStats
    UBYTE               pp_FlagForbid;
    UBYTE               pp_FlagWait;
    UBYTE               pp_FlagPortInUse;  //for nt_IntPort....not used
    UBYTE               pp_BusyCounter;

    volatile UBYTE      pp_ExternalInt;
    volatile UBYTE      pp_ExceptionMode;
    
    ULONG               pp_NumAllTasks;
    ULONG               pp_StartTBL;
    ULONG               pp_CurrentTBL;
    ULONG               pp_SystemLoad;
    ULONG               pp_CPULoad;

    /* Placeholder for NULL-Task context */
    APTR                pp_iFrame;

    /* Crash report buffer, allocated by the m68k side */
    struct PPCCrashInfo *pp_CrashInfo;

    struct MsgPortPPC*  pp_CurrentPort;

    LONG                pp_LowActivityPriOffset;
    ULONG               pp_BusClock;
    ULONG               pp_Quantum;
    ULONG               pp_StdQuantum;
    ULONG               pp_NumRun68k;

    struct MinList      pp_TaskLinks;

    /* Private per core data */
    struct MFSide       pp_SideM68k;
    UBYTE               pp_PadM68k[64 - sizeof(struct MFSide)];
    struct MFSide       pp_SidePPC;
    UBYTE               pp_PadPPC[64 - sizeof(struct MFSide)];

    /* Set by CausePPCInterrupt (68k) before the kick, cleared by VEC_EXTERNAL */
    volatile UBYTE      pp_ExternalInt68K;

    /* Set by the LoadSeg/NewLoadSeg patches, cleared by Exception_Entry, which flushes */
    volatile UBYTE      pp_ICacheFlush68K;

    /*
        Deferred start of the PPC (process.c, powerpc_proc): the first L_Open queues a
        message here and waits for the reply. The port is set up in init.c with
        PA_IGNORE, so messages queued before the library process takes it over are
        kept. pp_PPCReady is set, under Forbid, once the PPC kernel is up.
    */
    struct MsgPort      pp_InitPort;
    volatile UBYTE      pp_PPCReady;

    /*
        ENV:powerpc/LazyFPU, read once before the PPC starts; never changes afterwards.
        0: FP registers saved and loaded on every exception (as before).
        1: tasks run with MSR[FP] clear after a switch, FP state follows on first use.
    */
    UBYTE               pp_LazyFPU;
    UBYTE               pp_PadLazy;

    /*
        Lazy FPU (pp_LazyFPU): the task whose values are in the FP registers, or NULL
        when they belong to no task. Only the kernel changes it, in exception context
        (kernel.c: KFPUClaim, KFlushFPU, KFPUDisown). Only the owner may run with
        MSR[FP] set; every other task traps on its first FP instruction.
    */
    struct TaskPPC*     pp_FPUOwner;

    /*
        HAVE_MMU (ppc/mmu.c). Used by the PPC only, in exception context or before the
        first task. pp_MMUProbe is set by the boot tests: a DSI is recorded then and the
        access skipped, instead of being mapped or reported.
    */
    ULONG               pp_MMUMsr;      /* MSR_IR|MSR_DR with the MMU on, else 0: new tasks */
    struct BATArray     pp_MMUBATs[4];  /* the library's MMU state: BAT0-3, segment registers, SDR1 */
    ULONG               pp_MMUSegments[16];
    ULONG               pp_MMUSDR1;
    ULONG               pp_MMUHTab;
    ULONG               pp_MMUTest;
    ULONG               pp_MMUEvict;
    ULONG               pp_MMUEvicted;
    ULONG               pp_MMUPageFaults;
    ULONG               pp_MMUProbe;
    ULONG               pp_MMUProbeHits;
    ULONG               pp_MMUProbeDAR;
    ULONG               pp_MMUProbeDSISR;
};

_Static_assert(offsetof(struct PrivatePPCBase, pp_FPUOwner) % 4 == 0, "pp_FPUOwner word-aligned");

_Static_assert(sizeof(struct MFSide) <= 64, "MFSide fits one line");
_Static_assert(offsetof(struct PrivatePPCBase, pp_SidePPC) -
               offsetof(struct PrivatePPCBase, pp_SideM68k) == 64, "sides on separate lines");

/*
    Words used with lwarx/stwcx. (LockMutexPPC) must be 4-byte aligned. The library
    is built with -fpack-struct=2, so a struct change could silently break that.
*/
_Static_assert(offsetof(struct PrivatePPCBase, pp_Mutex) % 4 == 0, "pp_Mutex word-aligned");
_Static_assert(offsetof(struct PrivatePPCBase, pp_SemWaitList.ls_Reserved) % 4 == 0, "pp_SemWaitList mutex word-aligned");
_Static_assert(offsetof(struct PrivatePPCBase, pp_SemTaskList.ls_Reserved) % 4 == 0, "pp_SemTaskList mutex word-aligned");
_Static_assert(offsetof(struct PrivatePPCBase, pp_SemSemList.ls_Reserved) % 4 == 0, "pp_SemSemList mutex word-aligned");
_Static_assert(offsetof(struct PrivatePPCBase, pp_SemPortList.ls_Reserved) % 4 == 0, "pp_SemPortList mutex word-aligned");
_Static_assert(offsetof(struct PrivatePPCBase, pp_SemSnoopList.ls_Reserved) % 4 == 0, "pp_SemSnoopList mutex word-aligned");
_Static_assert(offsetof(struct PrivatePPCBase, pp_SemMemory.ls_Reserved) % 4 == 0, "pp_SemMemory mutex word-aligned");
_Static_assert(offsetof(struct NewTask, nt_SSReserved1) % 4 == 0, "task port semaphore mutex word-aligned");

#if defined(__mc68000__)
#  define pp_MFSelf   pp_SideM68k
#  pragma GCC poison  pp_SidePPC
#else
#  define pp_MFSelf   pp_SidePPC
#  pragma GCC poison  pp_SideM68k
#endif

#define RED_ZONE_SIZE           256
#define STACK_ALLOC_SIZE        (RED_ZONE_SIZE + 32)

#define LIB_POSSIZE             sizeof(struct PrivatePPCBase)
#define LIB_NEGSIZE             ((NEGSIZE + 3) & -4)

#define STATUS_IDLE             0x69646c65
#define STATUS_MSG              0x006d7367
#define STATUS_ACK              0x0061636b

enum XMsgType {
    XMSG_SIGNAL_M68K_TASK = 1,
    XMSG_CAUSE,
    XMSG_CALL_M68K_IN_SUPERSTATE,
    XMSG_KPRINTF,
};

struct XMessage {
    enum XMsgType id;
    union {
        struct {
            struct Task*        task;
            ULONG               sigset;
        } xmSignalM68kTask;
        struct {
            struct Interrupt*   interrupt;
        } xmCause;
        struct {
            ULONG               code;
            ULONG               offset;
            ULONG               dn[8];
            ULONG               an[7];
        } xmCallM68kInSuperstate;
        struct {
            const char *        msg;
            void *              args;
        } xmKPrintF;
    };
};

#endif /* _234234_POWERPC_H */
