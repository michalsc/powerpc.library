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

#pragma pack(push,2)
#include <powerpc/powerpc.h>
#include <powerpc/powerpc_protos.h>
#include "../src/powerpc.h"
#pragma pack(pop)

#include "version.h"
#include "../src/libstructs.h"
#include "support.h"
#include "kernel.h"
#include "../src/msgframe.h"
#include "../src/constants.h"
#include "prirule.h"
#include "libfunc.h"
#include "mmu.h"

/* DEBUG: log every change of the FPU owner (lazy FPU; one line per exchange) */
#define DEBUG_LAZY_FPU 0

static const ULONG NiceTable[] = { 
    16777216,18615487,20655176,22918352,25429504,
    28215802,31307392,34737726,38543921,42767158,
    47453133,52652548,58421659,64822890,71925500,
    79806339,88550677,98253128,109018671,120963790,
    134217728,148923894,165241406,183346820,203436034,
    225726413,250459137,277901812,308351367,342137263,
    379625063,421220380,467373275,518583118,575403996,
    638450708,708405415,786025023,872149370,967710316,
    1073741824
};

static inline uint32_t lwarx(volatile uint32_t *p)
{
    uint32_t v;
    __asm__ __volatile__("lwarx %0,0,%1" : "=r"(v) : "r"(p) : "memory");
    return v;
}

struct XBoot *WaitForXBoot()
{
    volatile uint32_t *mbox = (volatile uint32_t *)STARTUP_DOORBELL;
    union {
        struct XBoot *boot;
        uint32_t u32;
    } u;
    
    do {
        while ((u.u32 = lwarx(mbox)) == 0)
            __asm__ __volatile__(".long 0x7c20007c" ::: "memory");   /* waitrsv translating to wfe */

        __atomic_thread_fence(__ATOMIC_ACQUIRE);                     /* lwsync: XBoot contents after the pointer */
        *mbox = 0;                                                   /* consumed */
    } while(u.boot == NULL || u.boot->magic != XBOOT_MAGIC || u.boot->git_hash != GIT_HASH);

    return u.boot;
}

void initSema(struct PrivatePPCBase* PowerPCBase, struct SignalSemaphorePPC* SemaphorePPC)
{
    L_NewListPPC(PowerPCBase, (struct List*)&SemaphorePPC->ssppc_SS.ss_WaitQueue);
    struct LibSema* libSema = (struct LibSema*)SemaphorePPC;
    SemaphorePPC->ssppc_SS.ss_Owner = 0;
    SemaphorePPC->ssppc_SS.ss_NestCount = 0;
    SemaphorePPC->ssppc_SS.ss_QueueCount = -1;
    SemaphorePPC->ssppc_reserved = (APTR)&libSema->ls_Reserved;

    return;
}

/*
    GETINFO_CPUCLOCK: the G3-equivalent clock of the JIT. A bdnz loop runs one
    iteration per clock on a real 750 (branch folding), so iterations per second
    is the clock a PPC program sees. The loop count doubles
    until one pass takes at least 100 ms (the short passes also get the loop
    translated), then two more passes of that length; the best of the long
    passes counts. Rounded to 50 MHz below 1 GHz and to 100 MHz above, so the
    value stays the same from boot to boot. Measured once, in Start() before the
    m68k side is told the PPC is up: the PPC is started on the first OpenLibrary
    (process.c), and that opener may call GetInfo right away. EE is still off
    there, so no decrementer interrupt falls into a pass. (It used to run in
    Kryten, because during the Kickstart boot the busy 68k side slowed the loop by
    about 10%; the start is no longer part of that boot.)
*/
ULONG MeasureCPUClock(ULONG tbclock)
{
    const ULONG target = tbclock / 10;     /* 100 ms in timebase ticks */
    ULONG loops = 0x10000;
    ULONG best = 0;
    int longPasses = 0;

    while (longPasses < 3)
    {
        struct UInt64 prod;
        ULONG t0, t1, ticks;

        t0 = getTBL();
        /* nop + bdnz, not a bare bdnz: a branch to itself has displacement 0, which
         * the Emu68 JIT predicts as not taken, so every iteration left through a
         * side exit (15 ARM cycles). On a 750 the bdnz is folded, so the pair is
         * still one cycle per iteration. */
        asm volatile("mtctr %0\n1: nop\n bdnz 1b" :: "r"(loops) : "ctr");
        t1 = getTBL();
        ticks = t1 - t0;

        if (ticks < target)
        {
            if (loops >= 0x80000000)        /* cannot double any more: take what there is */
            {
                if (!ticks) break;
            }
            else
            {
                loops <<= 1;
                continue;
            }
        }

        /* loops * tbclock / ticks without a 64-bit division (no __udivdi3 here) */
        mulInt64(&prod, loops, tbclock);
        ULONG hz = Calculator(prod.ui_High, prod.ui_Low, ticks);

        if (hz > best)
            best = hz;
        longPasses++;
    }

    ULONG mhz = best / 1000000;
    ULONG step = (mhz < 1000) ? 50 : 100;

    return ((mhz + step / 2) / step) * step * 1000000;
}

void LibBaseSetup(struct PrivatePPCBase *PowerPCBase)
{
    extern UBYTE __noswitch_start;
    extern UBYTE __noswitch_end;

    L_NewListPPC(PowerPCBase, (struct List*)&PowerPCBase->pp_WaitingTasks);
    L_NewListPPC(PowerPCBase, (struct List*)&PowerPCBase->pp_AllTasks);
    L_NewListPPC(PowerPCBase, (struct List*)&PowerPCBase->pp_Snoop);
    L_NewListPPC(PowerPCBase, (struct List*)&PowerPCBase->pp_Semaphores);
    L_NewListPPC(PowerPCBase, (struct List*)&PowerPCBase->pp_RemovedExc);
    L_NewListPPC(PowerPCBase, (struct List*)&PowerPCBase->pp_ReadyExc);
    L_NewListPPC(PowerPCBase, (struct List*)&PowerPCBase->pp_InstalledExc);
    L_NewListPPC(PowerPCBase, (struct List*)&PowerPCBase->pp_ExcInterrupt);
    L_NewListPPC(PowerPCBase, (struct List*)&PowerPCBase->pp_ExcIABR);
    L_NewListPPC(PowerPCBase, (struct List*)&PowerPCBase->pp_ExcPerfMon);
    L_NewListPPC(PowerPCBase, (struct List*)&PowerPCBase->pp_ExcTrace);
    L_NewListPPC(PowerPCBase, (struct List*)&PowerPCBase->pp_ExcSystemCall);
    L_NewListPPC(PowerPCBase, (struct List*)&PowerPCBase->pp_ExcDecrementer);
    L_NewListPPC(PowerPCBase, (struct List*)&PowerPCBase->pp_ExcFPUn);
    L_NewListPPC(PowerPCBase, (struct List*)&PowerPCBase->pp_ExcProgram);
    L_NewListPPC(PowerPCBase, (struct List*)&PowerPCBase->pp_ExcAlign);
    L_NewListPPC(PowerPCBase, (struct List*)&PowerPCBase->pp_ExcIAccess);
    L_NewListPPC(PowerPCBase, (struct List*)&PowerPCBase->pp_ExcDAccess);
    L_NewListPPC(PowerPCBase, (struct List*)&PowerPCBase->pp_ExcMCheck);
    L_NewListPPC(PowerPCBase, (struct List*)&PowerPCBase->pp_ExcSysMan);
    L_NewListPPC(PowerPCBase, (struct List*)&PowerPCBase->pp_ExcTherMan);
    L_NewListPPC(PowerPCBase, (struct List*)&PowerPCBase->pp_WaitTime);
    L_NewListPPC(PowerPCBase, (struct List*)&PowerPCBase->pp_Ports);
    L_NewListPPC(PowerPCBase, (struct List*)&PowerPCBase->pp_NewTasks);
    L_NewListPPC(PowerPCBase, (struct List*)&PowerPCBase->pp_ReadyTasks);
    L_NewListPPC(PowerPCBase, (struct List*)&PowerPCBase->pp_RemovedTasks);
    L_NewListPPC(PowerPCBase, (struct List*)&PowerPCBase->pp_TaskLinks);           //a handler's SignalPPC, for HandleDeferred
    L_NewListPPC(PowerPCBase, (struct List*)&PowerPCBase->pp_MsgQueue);

    initSema(PowerPCBase, (struct SignalSemaphorePPC*)&PowerPCBase->pp_SemWaitList);
    initSema(PowerPCBase, (struct SignalSemaphorePPC*)&PowerPCBase->pp_SemTaskList);
    initSema(PowerPCBase, (struct SignalSemaphorePPC*)&PowerPCBase->pp_SemSemList);
    initSema(PowerPCBase, (struct SignalSemaphorePPC*)&PowerPCBase->pp_SemPortList);
    initSema(PowerPCBase, (struct SignalSemaphorePPC*)&PowerPCBase->pp_SemSnoopList);
    initSema(PowerPCBase, (struct SignalSemaphorePPC*)&PowerPCBase->pp_SemMemory);

    PowerPCBase->pp_LowerLimit = &__noswitch_start;
    PowerPCBase->pp_UpperLimit = &__noswitch_end;

    PowerPCBase->pp_NICETable = NiceTable;

    PowerPCBase->pp_IdUsrTasks = 100;
    PowerPCBase->pp_BusyCounter = 24;

    PowerPCBase->pp_LowActivityPri = PRI_MAXDIST;
    PowerPCBase->pp_CPUInfo = getPVR();

    /*
        On Emu68 the timebase and the decrementer tick at CNTFRQ. WarpOS
        defines them as ticking at bus clock / 4, and so do WaitTime,
        GetSysTimePPC and the programs that compute times from
        GETINFO_BUSCLOCK. The bus clock is therefore reported as 4 * CNTFRQ,
        while the quantum is counted in timebase ticks.
    */
    ULONG tbclock = getCNTFRQ();
    ULONG quantum = tbclock / 200;   /* 5ms */

    PowerPCBase->pp_LowActivityPriOffset = 0;
    PowerPCBase->pp_FPUOwner = NULL;

    PowerPCBase->pp_StdQuantum = quantum;
    PowerPCBase->pp_BusClock = 4 * tbclock;

    setDEC(PowerPCBase->pp_StdQuantum);
}

/*
    Top of the idle stack: the boot stack the reset vector sets up (r1 = 0xffefff00,
    see init.c), less one minimal frame. Start() never returns, so its frame is dead
    once the kernel idles.
*/
#define IDLE_STACK_TOP  KSTACK_TOP      /* support.h: also where an exception from a task switches to */

/* The idle task: no context of its own, every exit with no task running comes back here */
static void __attribute__((noreturn, used)) IdleLoop(void)
{
    while (1) { asm volatile(".long 0x7c00007c" ::: "memory"); }   /* wait */
}

/*
    Point the idle frame at a fresh IdleLoop: supervisor, EE on, own stack. Nothing
    from where idle was interrupted is kept -- there is nothing to keep -- so a fault
    with no task running is reported once and the kernel goes back to idling instead
    of returning to the faulting instruction. MSR is what Start() runs idle with.
*/
static void ResetIdleFrame(struct PrivatePPCBase* PowerPCBase)
{
    struct iframe* idle = (struct iframe*)PowerPCBase->pp_iFrame;

    idle->if_Context.ec_UPC.ec_SRR0 = (ULONG)IdleLoop;
    idle->if_Context.ec_SRR1        = MSR_IP | MSR_EE;     /* untranslated, as the kernel: no MMU switch for idling */
    idle->if_Context.ec_GPR[1]      = IDLE_STACK_TOP;
#if HAVE_MMU
    MMUInitFrame(PowerPCBase, idle);
#endif

    *(volatile ULONG*)IDLE_STACK_TOP = 0;      /* end of the back chain */
}

void Start()
{
    /* 
        We start in C as soon as possible. Reset MSR to known state first,
        do not enable interrupts yet because PowerPCBase is far from ready.
    */

    uint32_t msr = getMSR();
    setMSR(msr & MSR_IP);

    /* SPRG0: a pointer to scratch memory for good, as WarpOS sets it up (support.h); SPRG1..3 cleared */
    for (int i = 0; i < 8; i++)
        ((volatile ULONG*)SPRG0_SCRATCH)[i] = 0;
    asm volatile("mtsprg0 %0"::"r"(SPRG0_SCRATCH));
    asm volatile("mtsprg1 %0; mtsprg2 %0; mtsprg3 %0"::"r"(0));

    /* Nothing can be really done here until the PowerPC base is set up by m68k part */
    kprintf("[PPC] Booting Emu68-PowerPC Kernel\n");

    kprintf("[PPC] Waiting for powerpc.library to come up\n");

    volatile struct XBoot *boot = WaitForXBoot();
    
    kprintf("[PPC] Boot message received: %08x\n", boot);

    kprintf("[PPC] PowerPCBase = %08x\n", boot->ppcbase);

    struct PrivatePPCBase *PowerPCBase = (struct PrivatePPCBase *)boot->ppcbase;
    struct MFShared *shared = (struct MFShared *)boot->shared;

    setBASE(PowerPCBase);

    /* ExceptionEntry and new tasks take MSR_IR|MSR_DR from here: on only once MMUInit has run */
    PowerPCBase->pp_MMUMsr = 0;

#if HAVE_MMU
    /* Translation on before anything can take an exception */
    if (boot->mmu_flags & XBOOT_MMU_ON)
        MMUInit(PowerPCBase, boot->mmu_htab, boot->mmu_test);
#endif

    PatchLVOTable(&PowerPCBase->pp_Public);

    mf_side_init(&PowerPCBase->pp_MFSelf, shared, (struct MsgFrame *)boot->ppc_pool, boot->ppc_frames);

    /*
        GETINFO_CPUCLOCK: before the ID_SIG, so the first opener finds it set, and
        before LibBaseSetup arms the decrementer. With EE off, an expired decrementer
        stays pending for the whole measurement; that is the suspected reason for
        50 MHz in QEMU (200-300 when Kryten measured). Since the reset the
        decrementer is stopped (PPC_ExecutionLoop.cpp), so nothing is pending here.
    */
    PowerPCBase->pp_CPUSpeed = MeasureCPUClock(getCNTFRQ());
    kprintf("[PPC] CPU clock (G3 equivalent): %d MHz\n", PowerPCBase->pp_CPUSpeed / 1000000);

    LibBaseSetup(PowerPCBase);

    /*
        pp_iFrame is valid before the first exception. The 68k allocates it without
        MEMF_CLEAR, so clear it once: LoadFrame also loads FPRs and FPSCR from it.
    */
    {
        ULONG* p = (ULONG*)PowerPCBase->pp_iFrame;
        for (ULONG i = 0; i < sizeof(struct iframe) / sizeof(ULONG); i++)
            p[i] = 0;
    }
    ResetIdleFrame(PowerPCBase);

#if HAVE_MMU
    /* The tests take DSIs, which go through pp_iFrame: the idle frame is set up again */
    if ((boot->mmu_flags & XBOOT_MMU_TEST) && PowerPCBase->pp_MMUMsr)
    {
        MMUTest(PowerPCBase);
        ResetIdleFrame(PowerPCBase);
    }
#endif

    kprintf("[PPC] Ringing m68k back\n");

    boot->status = XBOOT_OK;

    xring_kick_m68k();

    struct MsgFrame *msg = KCreateMsgFramePPC(PowerPCBase);
    msg->mf_Identifier = ID_SIG;
    msg->mf_Arg[0] = (ULONG)PowerPCBase->pp_MasterProcess;
    msg->mf_Signals = 1 << SIGB_SINGLE;

    KSendMsgFramePPC(PowerPCBase, msg);

    kprintf("[PPC] Packet sent\n");

    /*
        EE ONLY NOW, WITH NOTHING OF Start() LEFT TO DO. An interrupt taken here
        leaves with no task running, and the exit then resumes the fresh idle frame
        (ResetIdleFrame), not this code. The decrementer armed in LibBaseSetup
        expires after 5 ms, and the kprintf calls above can take longer: with EE
        switched on before the ID_SIG was sent, that was enough to lose it, and the
        m68k side waited for ever in "Waiting for signal from interrupt".
    */
    msr = getMSR();
    setMSR(msr | MSR_EE);

    IdleLoop();
}

void InsertOnPri(struct PrivatePPCBase* PowerPCBase, struct List* list, struct TaskPPC* myTask)
{
    priInsert(PowerPCBase, (struct MinList*)list, myTask);
    return;
}

static BOOL excTimedDue(struct ExcData* excData, struct iframe* iframe)
{
    ULONG* deadline = (ULONG*)excData->ed_TimeBasePtr;

    if ((iframe->if_Context.ec_ExcID != EXCF_DECREMENTER) || (!deadline))
    {
        return TRUE;
    }

    if (excData->ed_TimeBaseLower == deadline[1])
    {
        return TRUE;
    }

    if ((getTBU() <= deadline[0]) && (getTBL() < deadline[1]))
    {
        return FALSE;
    }

    excData->ed_TimeBaseUpper = deadline[0];
    excData->ed_TimeBaseLower = deadline[1];

    return TRUE;
}

void CommonExcError(struct PrivatePPCBase* PowerPCBase, struct iframe* iframe);

/*
    LAZY FPU (ENV:powerpc/LazyFPU, pp_LazyFPU)

    StoreFrame and LoadFrame leave FPRs and FPSCR alone, ExceptionEntry does not
    switch FP on. The registers belong to pp_FPUOwner; their copy in the owner's
    frame is stale. Only the owner runs with MSR[FP] set (set and cleared on every
    switch-in, end of Exception_Entry); any other task traps on its first FP
    instruction, and KFPUClaim moves the registers over.

    THE KERNEL ITSELF USES NO FP. With FP off in exception context, an FP instruction
    there would raise the FP unavailable exception inside an exception, which is not
    recoverable (the SRR0/SRR1 staging registers are overwritten). The disassembly of the ROM shows FP only in
    the frame code, RunCPP (task context) and the %f path of vkprintf_pc; no kernel
    kprintf uses %f. Code that needs FP in exception context, and user code called
    from there, goes through KFPUCallout first.

    The register lists below have no clobbers on purpose: declaring f14-f31 would make
    GCC save and restore them in the prologue and epilogue, undoing the load. The
    kernel holds no values in FP registers (see above).
*/
static inline void FPUOn(void)
{
    setMSR(getMSR() | MSR_FP);
}

static void SaveFPU(struct EXCContext *ec)
{
    ULONG fpscr[2];

    asm volatile(
"       stfd    0, 0(%0)  \n"
"       stfd    1, 8(%0)  \n"
"       stfd    2, 16(%0)  \n"
"       stfd    3, 24(%0)  \n"
"       stfd    4, 32(%0)  \n"
"       stfd    5, 40(%0)  \n"
"       stfd    6, 48(%0)  \n"
"       stfd    7, 56(%0)  \n"
"       stfd    8, 64(%0)  \n"
"       stfd    9, 72(%0)  \n"
"       stfd    10, 80(%0)  \n"
"       stfd    11, 88(%0)  \n"
"       stfd    12, 96(%0)  \n"
"       stfd    13, 104(%0)  \n"
"       stfd    14, 112(%0)  \n"
"       stfd    15, 120(%0)  \n"
"       stfd    16, 128(%0)  \n"
"       stfd    17, 136(%0)  \n"
"       stfd    18, 144(%0)  \n"
"       stfd    19, 152(%0)  \n"
"       stfd    20, 160(%0)  \n"
"       stfd    21, 168(%0)  \n"
"       stfd    22, 176(%0)  \n"
"       stfd    23, 184(%0)  \n"
"       stfd    24, 192(%0)  \n"
"       stfd    25, 200(%0)  \n"
"       stfd    26, 208(%0)  \n"
"       stfd    27, 216(%0)  \n"
"       stfd    28, 224(%0)  \n"
"       stfd    29, 232(%0)  \n"
"       stfd    30, 240(%0)  \n"
"       stfd    31, 248(%0)  \n"
"       mffs    0           \n"
"       stfd    0, 0(%1)    \n"
    :: "b"(ec->ec_FPR), "b"(fpscr) : "memory");

    ec->ec_FPSCR = fpscr[1];
}

static void LoadFPU(struct EXCContext *ec)
{
    ULONG fpscr[2] = { 0, ec->ec_FPSCR };

    asm volatile(
"       lfd     0, 0(%1)    \n"
"       mtfsf   0xff, 0     \n"
"       lfd     0, 0(%0)  \n"
"       lfd     1, 8(%0)  \n"
"       lfd     2, 16(%0)  \n"
"       lfd     3, 24(%0)  \n"
"       lfd     4, 32(%0)  \n"
"       lfd     5, 40(%0)  \n"
"       lfd     6, 48(%0)  \n"
"       lfd     7, 56(%0)  \n"
"       lfd     8, 64(%0)  \n"
"       lfd     9, 72(%0)  \n"
"       lfd     10, 80(%0)  \n"
"       lfd     11, 88(%0)  \n"
"       lfd     12, 96(%0)  \n"
"       lfd     13, 104(%0)  \n"
"       lfd     14, 112(%0)  \n"
"       lfd     15, 120(%0)  \n"
"       lfd     16, 128(%0)  \n"
"       lfd     17, 136(%0)  \n"
"       lfd     18, 144(%0)  \n"
"       lfd     19, 152(%0)  \n"
"       lfd     20, 160(%0)  \n"
"       lfd     21, 168(%0)  \n"
"       lfd     22, 176(%0)  \n"
"       lfd     23, 184(%0)  \n"
"       lfd     24, 192(%0)  \n"
"       lfd     25, 200(%0)  \n"
"       lfd     26, 208(%0)  \n"
"       lfd     27, 216(%0)  \n"
"       lfd     28, 224(%0)  \n"
"       lfd     29, 232(%0)  \n"
"       lfd     30, 240(%0)  \n"
"       lfd     31, 248(%0)  \n"
    :: "b"(ec->ec_FPR), "b"(fpscr) : "memory");
}

static inline struct EXCContext *TaskContext(struct TaskPPC *task)
{
    return &((struct iframe *)task->tp_ContextMem)->if_Context;
}

/*
    pp_FPUOwner IS NOT TRUSTED BLINDLY: before the registers are saved into the owner's
    frame, the owner must still look like a live PPC task. A task leaving for good is
    disowned (KFPUDisown), so a failing check means a path that was missed; the
    registers are then dropped, not written into memory that may be reused already.
    pp_AllTasks cannot be walked here: it is changed in task context under
    pp_SemTaskList, which the kernel cannot take. The checks use the task alone:
    every removal (DeleteTaskPPC, CommonExcError) clears tp_TaskPtr, and creation
    sets the back pointer before the task can run.
*/
static BOOL KFPUOwnerValid(struct TaskPPC *owner)
{
    struct TaskPtr *tptr;

    if (((ULONG)owner & 3) || (owner->tp_Task.tc_Node.ln_Type != NT_PPCTASK))
        return FALSE;
    if (owner->tp_Task.tc_State == TS_REMOVED)
        return FALSE;
    tptr = (struct TaskPtr *)owner->tp_TaskPtr;
    if ((tptr == NULL) || ((ULONG)tptr & 1) || (tptr->tptr_Task != owner))
        return FALSE;
    if ((owner->tp_ContextMem == NULL) || ((ULONG)owner->tp_ContextMem & 3))
        return FALSE;

    return TRUE;
}

/* The owner's registers go to its frame, if the owner still checks out */
static void KFPUSaveOwner(struct TaskPPC *owner)
{
    if (KFPUOwnerValid(owner))
    {
        SaveFPU(TaskContext(owner));
        TaskContext(owner)->ec_SRR1 &= ~MSR_FP;
    }
    else
    {
        kprintf("[PPC] FPU: owner %08x is no live task any more, its FP registers are dropped\n", (ULONG)owner);
    }
}

/* FP unavailable exception of a task: the registers become its own */
static void KFPUClaim(struct PrivatePPCBase *PowerPCBase, struct TaskPPC *task)
{
    struct TaskPPC *owner = PowerPCBase->pp_FPUOwner;

    if (owner == task)
        return;

    FPUOn();

    if (owner)
        KFPUSaveOwner(owner);

    LoadFPU(TaskContext(task));
    PowerPCBase->pp_FPUOwner = task;

#if DEBUG_LAZY_FPU
    kprintf("[PPC] FPU: '%s' takes over from '%s'\n",
            task->tp_Task.tc_Node.ln_Name,
            owner ? owner->tp_Task.tc_Node.ln_Name : "(none)");
#endif
}

/*
    The owner's registers go back to its frame, and nobody owns them: the kernel
    can read or change any frame's FP values, or use the FP registers, afterwards.
    The owner traps on its next FP instruction and reloads from its frame.
*/
static void KFlushFPU(struct PrivatePPCBase *PowerPCBase)
{
    struct TaskPPC *owner = PowerPCBase->pp_FPUOwner;

    if (owner)
    {
        FPUOn();
        KFPUSaveOwner(owner);
        PowerPCBase->pp_FPUOwner = NULL;
    }
}

/* Before user code runs in exception context: it may use FP and read the frame's FP values */
static void KFPUCallout(struct PrivatePPCBase *PowerPCBase)
{
    if (PowerPCBase->pp_LazyFPU)
    {
        KFlushFPU(PowerPCBase);
        FPUOn();
    }
}

/* A task leaves for good (ended, crashed, deleted): its registers are worthless */
static void KFPUDisown(struct PrivatePPCBase *PowerPCBase, struct TaskPPC *task)
{
    if (PowerPCBase->pp_FPUOwner == task)
        PowerPCBase->pp_FPUOwner = NULL;
}

/*
    EXCF_SMALLCONTEXT: the handler runs with the interrupted code's registers
    loaded, r2 = EXCATTR_DATA and r3 = a struct XContext (xco_ExcID, xco_R3),
    and the library stores them back as the handler leaves them: r0 and r4-r31,
    CTR and XER, and r3 through xco_R3. It runs on this exception's stack, so
    r1 is not the task's and is not stored back, nor is r2. CR and LR stay the
    frame's: the XContext offers no way to change them, and a handler written
    in C changes CR fields it need not keep (as the library of Dennis van der
    Boon, kernel.s _SmallExcHandler). FPRs are neither loaded nor stored.

    SmallExcCall(code, data, xcontext, context): the caller's non-volatiles
    r13-r31, r2 and CR are saved in its own 160-byte frame, the only registers
    the handler's values replace. Frame: 16..91 r13-r31, 96 r2, 100 context,
    104 xcontext, 108 status, 112 the handler's r4, 116 CR, 164 the caller's lr.
*/
#define SEC_CTR     __builtin_offsetof(struct EXCContext, ec_CTR)
#define SEC_XER     __builtin_offsetof(struct EXCContext, ec_XER)
#define SEC_CR      __builtin_offsetof(struct EXCContext, ec_CR)
#define SEC_GPR(n)  (__builtin_offsetof(struct EXCContext, ec_GPR) + 4 * (n))

ULONG SmallExcCall(APTR code, ULONG data, struct XContext* xc, struct EXCContext* ctx);

void __attribute__((used)) __stub_small_exc_call(void)
{
asm volatile(
"       .globl  SmallExcCall                \n"
"SmallExcCall:                              \n"
"       stwu    %%r1, -160(%%r1)            \n"
"       mflr    %%r0                        \n"
"       stw     %%r0, 164(%%r1)             \n"
"       stmw    %%r13, 16(%%r1)             \n"
"       stw     %%r2, 96(%%r1)              \n"
"       stw     %%r6, 100(%%r1)             \n"
"       stw     %%r5, 104(%%r1)             \n"
"       mfcr    %%r0                        \n" /* cr2-cr4 are the caller's too */
"       stw     %%r0, 116(%%r1)             \n"
"       mtlr    %%r3                        \n" /* the handler                  */
"       mr      %%r2, %%r4                  \n" /* EXCATTR_DATA                 */
"       mr      %%r3, %%r6                  \n" /* the context, loaded from r3  */
"       lwz     %%r0, %[ctr](%%r3)          \n"
"       mtctr   %%r0                        \n"
"       lwz     %%r0, %[xer](%%r3)          \n"
"       mtxer   %%r0                        \n"
"       lwz     %%r0, %[cr](%%r3)           \n"
"       mtcr    %%r0                        \n"
"       lwz     %%r0, %[g0](%%r3)           \n"
"       lwz     %%r4, %[g4](%%r3)           \n"
"       lwz     %%r5, %[g5](%%r3)           \n"
"       lwz     %%r6, %[g6](%%r3)           \n"
"       lwz     %%r7, %[g7](%%r3)           \n"
"       lwz     %%r8, %[g8](%%r3)           \n"
"       lwz     %%r9, %[g9](%%r3)           \n"
"       lwz     %%r10, %[g10](%%r3)         \n"
"       lwz     %%r11, %[g11](%%r3)         \n"
"       lwz     %%r12, %[g12](%%r3)         \n"
"       lmw     %%r13, %[g13](%%r3)         \n" /* base r3, outside r13-r31     */
"       lwz     %%r3, 104(%%r1)             \n" /* the XContext                 */
"       blrl                                \n"
"       stw     %%r3, 108(%%r1)             \n" /* the status                   */
"       stw     %%r4, 112(%%r1)             \n"
"       lwz     %%r4, 100(%%r1)             \n" /* the context                  */
"       stw     %%r0, %[g0](%%r4)           \n"
"       stw     %%r5, %[g5](%%r4)           \n"
"       stw     %%r6, %[g6](%%r4)           \n"
"       stw     %%r7, %[g7](%%r4)           \n"
"       stw     %%r8, %[g8](%%r4)           \n"
"       stw     %%r9, %[g9](%%r4)           \n"
"       stw     %%r10, %[g10](%%r4)         \n"
"       stw     %%r11, %[g11](%%r4)         \n"
"       stw     %%r12, %[g12](%%r4)         \n"
"       stmw    %%r13, %[g13](%%r4)         \n"
"       lwz     %%r0, 112(%%r1)             \n"
"       stw     %%r0, %[g4](%%r4)           \n"
"       mfctr   %%r0                        \n"
"       stw     %%r0, %[ctr](%%r4)          \n"
"       mfxer   %%r0                        \n"
"       stw     %%r0, %[xer](%%r4)          \n"
"       lwz     %%r0, 116(%%r1)             \n"
"       mtcr    %%r0                        \n"
"       lwz     %%r2, 96(%%r1)              \n"
"       lmw     %%r13, 16(%%r1)             \n"
"       lwz     %%r0, 164(%%r1)             \n"
"       mtlr    %%r0                        \n"
"       lwz     %%r3, 108(%%r1)             \n"
"       addi    %%r1, %%r1, 160             \n"
"       blr                                 \n"
:
:[ctr]"i"(SEC_CTR), [xer]"i"(SEC_XER), [cr]"i"(SEC_CR),
 [g0]"i"(SEC_GPR(0)), [g4]"i"(SEC_GPR(4)), [g5]"i"(SEC_GPR(5)), [g6]"i"(SEC_GPR(6)),
 [g7]"i"(SEC_GPR(7)), [g8]"i"(SEC_GPR(8)), [g9]"i"(SEC_GPR(9)), [g10]"i"(SEC_GPR(10)),
 [g11]"i"(SEC_GPR(11)), [g12]"i"(SEC_GPR(12)), [g13]"i"(SEC_GPR(13))
);
}

static ULONG SmallExcHandler(struct PrivatePPCBase* PowerPCBase, struct ExcData* data, struct iframe* iframe)
{
    struct XContext xc;
    ULONG status;

    xc.xco_ExcID = iframe->if_Context.ec_ExcID;
    xc.xco_R3    = iframe->if_Context.ec_GPR[3];

    KFPUCallout(PowerPCBase);   /* a handler that uses FP must not trap in exception context */
    status = SmallExcCall(data->ed_Code, data->ed_Data, &xc, &iframe->if_Context);

    iframe->if_Context.ec_GPR[3] = xc.xco_R3;
    return status;
}

ULONG CommonExcHandler(struct PrivatePPCBase* PowerPCBase, struct iframe* iframe, struct List* excList)
{
    struct ExcData* nxtNode;
    struct ExcData* currNode = (struct ExcData*)excList->lh_Head;
    ULONG status = EXCRETURN_NORMAL;

    while ((nxtNode = (struct ExcData*)currNode->ed_Node.ln_Succ) != NULL)
    {
        if (currNode->ed_ExcID & iframe->if_Context.ec_ExcID)
        {
            if ((currNode->ed_Flags & EXCF_GLOBAL) || ((currNode->ed_Flags & EXCF_LOCAL) && (currNode->ed_Task) && (currNode->ed_Task == PowerPCBase->pp_ThisPPCProc)))
            {
                /*
                 * After the task test and before the context branch, which is
                 * where the original puts it -- powerpc.p:6870 ".notaskcheck"
                 * then the DECEXC block, then "bittst r7,EXCP_LARGECONTEXT".
                 * Skipping is the original's "b .next": the handler keeps its
                 * place in the list and is reconsidered on the next tick.
                 */
                if (!excTimedDue(currNode, iframe))
                {
                    currNode = nxtNode;
                    continue;
                }

                if (currNode->ed_Flags & EXCF_LARGECONTEXT)
                {
                    KFPUCallout(PowerPCBase);   /* the context holds the FPRs, the handler may use FP */
                    status = CallHandler(currNode->ed_Code, currNode->ed_Data, &iframe->if_Context);
                    
                }
                else if (currNode->ed_Flags & EXCF_SMALLCONTEXT)
                {
                    status = SmallExcHandler(PowerPCBase, currNode, iframe);
                }
                if (status == EXCRETURN_ABORT)
                {
                    break;
                }
            }
        }
        currNode = nxtNode;
    }

    if ((status == EXCRETURN_NORMAL) && (iframe->if_Context.ec_ExcID != EXCF_DACCESS))
    {
        CommonExcError(PowerPCBase, iframe);
    }
    return status;              /* the DSI case asks: ABORT claimed the fault */
}

void HandleDeferred(struct PrivatePPCBase* PowerPCBase)
{
    if (PowerPCBase->pp_FlagPortInUse)
    {
        struct MsgPortPPC* port = PowerPCBase->pp_CurrentPort;
        struct Node* msg;

        while ((msg = L_RemHeadPPC(PowerPCBase, &port->mp_IntMsg)) != NULL)
        {
            L_AddTailPPC(PowerPCBase, (struct List*)&port->mp_Port.mp_MsgList, msg);
        }
        PowerPCBase->pp_FlagPortInUse = 0;
    }

    struct TaskLink* link;

    while ((link = (struct TaskLink*)L_RemHeadPPC(PowerPCBase, (struct List*)&PowerPCBase->pp_TaskLinks)) != NULL)
    {
        struct TaskPPC* task = (struct TaskPPC*)link->tl_Task;
        ULONG signals = link->tl_Sig;

        link->tl_Used = 0;

        if (task->tp_Task.tc_State == TS_REMOVED)
        {
            continue;
        }

        ULONG sigmask = (task->tp_Task.tc_SigRecvd | signals) & task->tp_Task.tc_SigExcept;

        if (sigmask)
        {
            task->tp_Task.tc_SigRecvd |= sigmask;
            signals &= ~sigmask;
            PowerPCBase->pp_TaskExcept = task;
        }

        task->tp_Task.tc_SigRecvd |= signals;

        if (task->tp_Task.tc_State == TS_CHANGING)
        {
            task->tp_Task.tc_State = TS_RUN;
        }
    }
    return;
}


#define MSG_SETSTATE(task, state)                                   \
    do                                                              \
    {                                                               \
        if ((task)->tp_Task.tc_State != TS_REMOVED)                 \
        {                                                           \
            (task)->tp_Task.tc_State = (state);                     \
        }                                                           \
    } while (0)

/********************************************************************************************
*
*	This function dispatches new PPC tasks, switches between tasks and redirect signals.
*
*********************************************************************************************/

void HandleMsgs(struct PrivatePPCBase* PowerPCBase)
{
    struct MsgFrame* currMsg = (struct MsgFrame*)PowerPCBase->pp_MsgQueue.mlh_Head;
    struct MsgFrame* nxtMsg;

    while ((nxtMsg = (struct MsgFrame*)currMsg->mf_Message.mn_Node.ln_Succ) != NULL)
    {
        // kprintf("[PPC] Handling msgFrame %08x with identifier %08x\n", currMsg, currMsg->mf_Identifier);

        switch (currMsg->mf_Identifier)
        {
            case ID_TPPC:
            case ID_DONE:
            case ID_END:
            case ID_DNLL:
            {
                struct TaskPPC* myTask = currMsg->mf_PPCTask;
                if ((currMsg->mf_Identifier == ID_TPPC) && (!(myTask)))
                {
                    L_RemovePPC(PowerPCBase, (struct Node*)currMsg);
                    L_AddTailPPC(PowerPCBase, (struct List*)&PowerPCBase->pp_NewTasks, (struct Node*)currMsg);
                }
                else
                {
                    struct MsgPortPPC* myPort = myTask->tp_Msgport;
                    if (myPort->mp_Semaphore.ssppc_SS.ss_QueueCount == -1)
                    {
                        L_RemovePPC(PowerPCBase, (struct Node*)currMsg);

                        ULONG signal = 1 << (myPort->mp_Port.mp_SigBit);

                        /* queue first, signal second -- the same order as the
                         * ID_RXPPC and ID_XPPC handlers below, FIXES.md item
                         * 20; this site had been left the other way round */
                        L_AddTailPPC(PowerPCBase, &myPort->mp_Port.mp_MsgList, (struct Node*)currMsg);
                        myTask->tp_Task.tc_SigRecvd |= signal;

                        if (currMsg->mf_Identifier == ID_DONE)
                        {
                            /*
                             * ASSIGN the mirror's mask over this task's, as
                             * the original does at powerpc.p:14975-14976 and
                             * :15711-15712 ("lwz XPP_SIGALLOC / stw
                             * TC_SIGALLOC") and Sonnet at ppcfunctions.p:
                             * 10334-10335. The 68k side assigns the other way
                             * on every T68K, keeping its port bit; see
                             * functions68k.c. An OR here ratcheted; nothing
                             * here collided.
                             */
                            myTask->tp_Task.tc_SigAlloc = currMsg->mf_Arg[1];
                        }
                        MSG_SETSTATE(myTask, (myTask == PowerPCBase->pp_ThisPPCProc) ? TS_RUN : TS_READY);
                    }
                }
                break;
            }
            case ID_XMSG:
            {
                struct MsgPortPPC* myPort = (struct MsgPortPPC*)currMsg->mf_Message.mn_ReplyPort;
                if (myPort->mp_Semaphore.ssppc_SS.ss_QueueCount != -1)
                {
                    break;
                }

                struct MsgFrame* oldMsg = (struct MsgFrame*)currMsg->mf_Arg[0];

                L_RemovePPC(PowerPCBase, (struct Node*)currMsg);
                KFreeMsgFramePPC(PowerPCBase, currMsg);

                myPort = (struct MsgPortPPC*)oldMsg->mf_Message.mn_ReplyPort;
                struct TaskPPC* sigTask = (struct TaskPPC*)myPort->mp_Port.mp_SigTask;

                if (!(sigTask))
                {
                    break;
                }

                ULONG signal = 1 << (myPort->mp_Port.mp_SigBit);

                /*
                 * QUEUE FIRST, SIGNAL SECOND -- FIXES.md item 20.
                 *
                 * This was the other way round. exec's PutMsg queues the
                 * message and then signals mp_SigTask, for the reason that
                 * makes this order mandatory rather than tidy: a woken task
                 * does GetMsg, and if the signal arrives before the message
                 * is linked it finds the port empty, consumes the signal and
                 * waits again. The message then sits on the port with
                 * nothing left to announce it.
                 *
                 * The 22 Oct sigdump ring caught exactly that state on both
                 * sides of a hung ScummVM: "1 MESSAGE(S) QUEUED, OWNER WAITS
                 * ON BIT n, AND THAT BIT IS NOT SET".
                 */
                L_AddTailPPC(PowerPCBase, &myPort->mp_Port.mp_MsgList, (struct Node*)oldMsg);
                sigTask->tp_Task.tc_SigRecvd |= signal;

                MSG_SETSTATE(sigTask, (sigTask == PowerPCBase->pp_ThisPPCProc) ? TS_RUN : TS_READY);
                break;
            }
            case ID_XPPC:
            {
                struct MsgPortPPC* myPort = (struct MsgPortPPC*)currMsg->mf_Arg[0];
                if (myPort->mp_Semaphore.ssppc_SS.ss_QueueCount != -1)
                {
                    break;
                }

                struct Node* xMsg = (struct Node*)currMsg->mf_Arg[1];

                L_RemovePPC(PowerPCBase, (struct Node*)currMsg);
                KFreeMsgFramePPC(PowerPCBase, currMsg);

                struct TaskPPC* sigTask = (struct TaskPPC*)myPort->mp_Port.mp_SigTask;

                if (!(sigTask))
                {
                    break;
                }

                ULONG signal = 1 << (myPort->mp_Port.mp_SigBit);

                /* queue first, signal second -- FIXES.md item 20, same as
                 * the ID_RXPPC handler above, which carries the reasoning */
                L_AddTailPPC(PowerPCBase, &myPort->mp_Port.mp_MsgList, xMsg);
                sigTask->tp_Task.tc_SigRecvd |= signal;

                MSG_SETSTATE(sigTask, (sigTask == PowerPCBase->pp_ThisPPCProc) ? TS_RUN : TS_READY);
                break;
            }
            case ID_LLPP:
            {
                struct PrivateTask* myTask = (struct PrivateTask*)PowerPCBase->pp_ThisPPCProc;

                if ((myTask) && (myTask->pt_Mirror68K == (struct Task*)currMsg->mf_Arg[0]))
                {
                    MSG_SETSTATE(&myTask->pt_Task, TS_RUN);
                    myTask->pt_Task.tp_Task.tc_SigRecvd |= currMsg->mf_Signals;
                }
                else
                {
                    struct PrivateTask* nxtTask;
                    struct PrivateTask* currTask = (struct PrivateTask*)PowerPCBase->pp_WaitingTasks.mlh_Head;
                    while ((nxtTask = (struct PrivateTask*)currTask->pt_Task.tp_Task.tc_Node.ln_Succ) != NULL)
                    {
                        if (currTask->pt_Mirror68K == (struct Task*)currMsg->mf_Arg[0])
                        {
                            MSG_SETSTATE(&currTask->pt_Task, TS_READY);
                            currTask->pt_Task.tp_Task.tc_SigRecvd |= currMsg->mf_Signals;
                            break;
                        }
                        currTask = nxtTask;
                    }
                    if (!(nxtTask))
                    {
                        currTask = (struct PrivateTask*)PowerPCBase->pp_ReadyTasks.mlh_Head;
                        while ((nxtTask = (struct PrivateTask*)currTask->pt_Task.tp_Task.tc_Node.ln_Succ) != NULL)
                        {
                            if (currTask->pt_Mirror68K == (struct Task*)currMsg->mf_Arg[0])
                            {
                                currTask->pt_Task.tp_Task.tc_SigRecvd |= currMsg->mf_Signals;
                                break;
                            }
                            currTask = nxtTask;
                        }
                    }
                }
                L_RemovePPC(PowerPCBase, (struct Node*)currMsg);
                KFreeMsgFramePPC(PowerPCBase, currMsg);
                break;
            }
            default:
            {
                L_RemovePPC(PowerPCBase, (struct Node*)currMsg);
                KFreeMsgFramePPC(PowerPCBase, currMsg);
            }
        }
        currMsg = nxtMsg;
    }
    return;
}

void TaskCheck(struct PrivatePPCBase* PowerPCBase)
{
    ULONG mask = 0;
    struct TaskPPC* currTask = PowerPCBase->pp_ThisPPCProc;

    if(currTask)
    {
        /*
         * E6 (REVIEW-LIB.md): THE GATE IS THE CODE, NOT THE DATA. This test read
         * tc_ExceptData and then called tc_ExceptCode without a look at it. A task
         * whose handler was in tc_ExceptCode and whose tc_ExceptData was NULL
         * (SetExceptPPC with flag 0 hands the structure's own value to r2) had its
         * armed signals left pending and its handler unrun; a task with
         * tc_ExceptData set (SetExceptPPC with flag 1 stores r2) and tc_ExceptCode
         * NULL had the kernel call address 0 in supervisor mode at its first armed
         * signal. WarpOS tests the code (powerpc.p:4011-4013) and loads r2 from
         * tc_ExceptData whatever it holds (:4031), and its autodoc calls
         * tc_ExceptCode the handler: THIS MATCHES WarpOS and DIVERGES from 17.13b
         * and 17.15, which test the data (setupppc.p:3637-3639, src_175/kernel.c:475).
         * A NULL code leaves the signals pending as ordinary ones, and the
         * waiting-task scan at the end of this function wakes a sleeper on them in
         * this pass. Test: tests/excgate.
         */
        if ((PowerPCBase->pp_TaskExcept) && (PowerPCBase->pp_TaskExcept == currTask) &&
            (currTask->tp_Task.tc_ExceptCode) && (mask = currTask->tp_Task.tc_SigRecvd & currTask->tp_Task.tc_SigExcept))
        {
            currTask->tp_Task.tc_SigRecvd &= ~mask;
            currTask->tp_Task.tc_SigExcept &= ~mask;

            KFPUCallout(PowerPCBase);
            ULONG signal = CallHandler(currTask->tp_Task.tc_ExceptCode, (ULONG)currTask->tp_Task.tc_ExceptData, (APTR)mask);

            currTask->tp_Task.tc_SigExcept |= signal;
        }
    }

    /*
     * pp_TaskExcept IS CLEARED ON EVERY PASS, as 17.13b's kernel does
     * (setupppc.p:3631-3634), whether or not it named the current task.
     * CheckExcSignal waits for it to clear (supportppc.c:379), and nothing
     * cleared it, so a SignalPPC that hit a task's exception signals hung its
     * sender. FIXES.md "#1 PART B DESIGNED, AND A THIRD DEFECT (C)", 1 Nov 2026.
     */
    PowerPCBase->pp_TaskExcept = 0;

    if (!(PowerPCBase->pp_FlagWait))
    {
        struct WaitTime* currWait = (struct WaitTime*)PowerPCBase->pp_WaitTime.mlh_Head;
        struct WaitTime* nxtWait;

        while ((nxtWait = (struct WaitTime*)currWait->wt_Node.ln_Succ) != NULL)
        {
            ULONG tbu, tbl, lo;
            LONG hi;
            LONG expired = 0;

            /*
             * THE TIMEBASE IS READ WITH A RETRY, as powerpc.p:4118 does it:
             *
             *     .retry  mftbu r5 / mftbl r6 / mftbu r0
             *             cmplw r0,r5 / bne .retry
             *
             * This was "wt_TimeUpper < getTBU() || (wt_TimeUpper == getTBU()
             * && wt_TimeLower < getTBL())" -- three separate reads inside one
             * expression, with no retry, so a TBL wrap between them could
             * skip an entry for that pass. myWaitTime itself already reads
             * the timebase with a retry loop when it COMPUTES the deadline
             * (functionsppc.c:2254); only the comparison was careless.
             */
            while (1)
            {
                tbu = getTBU();
                tbl = getTBL();
                if (tbu == getTBU())
                {
                    break;
                }
            }

            /*
             * A REAL 64-BIT SUBTRACT, "now - deadline", as powerpc.p:4124
             * does with subfc/subfe. -- not two independent comparisons.
             */
            lo = tbl - currWait->wt_TimeLower;
            hi = (LONG)(tbu - currWait->wt_TimeUpper
                        - ((tbl < currWait->wt_TimeLower) ? 1 : 0));

            if (hi >= 0)
            {
                expired = 1;                    /* deadline is behind us */
            }
            else if ((hi == -1) && ((LONG)lo <= 0))
            {
                /*
                 * "(LONG)lo <= 0" IS THE ORIGINAL'S "tstw r6 / bgt .settimer",
                 * powerpc.p:4129-4130, and the first version of this rewrite
                 * left it out. Without it a deadline between 2^31 and 2^32
                 * ticks ahead -- hi == -1 with a positive low word, about
                 * 86 to 172 seconds here -- passed the DEVIATION test below
                 * as if it were marginally early and fired immediately.
                 */
                /*
                 * DEVIATION, powerpc.p:32 = 100 and :4131 "cmpwi r6,-DEVIATION
                 * / bge .signal". A deadline within 100 ticks counts as
                 * reached, so an entry that is marginally early is not left
                 * for another pass -- which is how a timer gets reported as
                 * never arriving.
                 */
                if ((LONG)lo >= -DEVIATION)
                {
                    expired = 1;
                }
            }

            if (expired)
            {
                if ((currTask) && (currTask == currWait->wt_Task))
                {
                    currWait->wt_Task->tp_Task.tc_State = TS_RUN;
                }
                else
                {
                    currWait->wt_Task->tp_Task.tc_State = TS_READY;
                }
                currWait->wt_Task->tp_Task.tc_SigRecvd |= SIGF_WAIT;
                L_RemovePPC(PowerPCBase, (struct Node*)currWait);
            }
            else if (hi == -1)
            {
                /*
                 * .settimer, powerpc.p:4134: narrow PPC_DELAY to the time
                 * still to run, so the NEXT decrementer lands when this timer
                 * is due. Ours never did this, so an expiry was only noticed
                 * when an exception happened for some other reason.
                 *
                 * pp_Quantum IS PPC_DELAY (see the note at the top of this
                 * file) and Exception_Entry resets it to pp_StdQuantum each
                 * pass, so narrowing it here is per-pass and cannot
                 * accumulate. Only the hi == -1 case is used: that is the
                 * only one where the low word is a meaningful remaining
                 * count, and the original's path for a far-future deadline
                 * negates a value that is not one.
                 */
                ULONG remaining = (ULONG)(-((LONG)lo));

                if (remaining < PowerPCBase->pp_Quantum)
                {
                    PowerPCBase->pp_Quantum = remaining;
                }
            }
            currWait = nxtWait;
        }
    }

    struct TaskPPC* currWTask = (struct TaskPPC*)PowerPCBase->pp_WaitingTasks.mlh_Head;
    struct TaskPPC* nxtWTask;

    while ((nxtWTask = (struct TaskPPC*)currWTask->tp_Task.tc_Node.ln_Succ) != NULL)
    {
        if ((currWTask->tp_Task.tc_State == TS_READY) || (currWTask->tp_Task.tc_SigWait & currWTask->tp_Task.tc_SigRecvd))
        {
            currWTask->tp_Task.tc_State = TS_READY;
            L_RemovePPC(PowerPCBase, (struct Node*)currWTask);
            //AddTailPPC((struct List*)&PowerPCBase->pp_ReadyTasks, (struct Node*)currWTask); //Enqueue on pri?

            /*
             * T9, REVIEW-LIB.md: THE WOKEN TASK GOES IN BY EFFECTIVE PRIORITY, as every other
             * insertion into pp_ReadyTasks does: SwitchPPC with priInsert (below) and CreateTaskPPC,
             * SignalPPC and SetTaskPriPPC through InsertOnPri. EnqueuePPC sorts on ln_Pri, which the
             * priority rule does not write, so a task that had used little CPU went behind every
             * ready task of its ln_Pri, and the scheduler, which looks at the head only, ran those
             * first: the delay was a quantum for each ready task ahead of it. WarpOS wakes with
             * EnqueueTask under NEWSCHEDULER (powerpc.p:4515-4526), which orders by dynamic priority
             * and applies the ceiling (:3047-3109); 17.13b appends to the tail of the list
             * (setupppc.p:3256-3264).
             */
            priInsert(PowerPCBase, &PowerPCBase->pp_ReadyTasks, currWTask);
        }
        currWTask = nxtWTask;
    }
    return;
}

void CPUStats(struct PrivatePPCBase* PowerPCBase)
{
    ULONG currentTBL = getTBL();
    ULONG prevTBL = PowerPCBase->pp_CurrentTBL;
    PowerPCBase->pp_CurrentTBL = currentTBL;

    /*
     * pp_FlagReschedule, FIXES.md item 17: four sites set it when the run
     * queue changes materially -- CreateTaskPPC inserting a ready task,
     * DeleteTaskPPC, SignalPPC waking a task that becomes top of the ready
     * list, and supportppc.c's task halt. IT IS ONLY CLEARED HERE. The sites
     * make the kernel look for a switch at once, and that is all WarpOS does
     * there: PPC_SCHEDULE skips the "is it time" test (powerpc.p:4416-4420).
     *
     * It also forced the statistics below at once until now. That block sets
     * tp_Elapsed to 0: two tasks that kept signalling each other never used up
     * a slice and left a third one 2 % of the processor (measured by Dennis van
     * der Boon on his library, 9e3b3bf, where this change comes from).
     */
    PowerPCBase->pp_FlagReschedule = 0;

    /*
     * BY TIME, EVERY 150 ms, as WarpOS (PPC_RESCH_TBL and RESCH_TICKS,
     * powerpc.p:4440-4462). It was every 25 exceptions: a task that causes
     * exceptions fast enough (a loop around SetTaskPriPPC or WaitTime(0, 1))
     * had its slice wiped before it was used up, took no decay, and kept every
     * ready task of its own priority waiting. The timebase counts at CNTFRQ.
     *
     * THE FIRST TIME IS WHEN A TASK RUNS. The figures describe tasks competing
     * for the CPU, and running the block during init crashed the library
     * (Task 0x0 at _CommonExcHandler+0x10C, FIXES.md item 17).
     */
    if (PowerPCBase->pp_StartTBL)
    {
        if ((currentTBL - PowerPCBase->pp_StartTBL) >= (getCNTFRQ() / 20) * 3)
        {
            PowerPCBase->pp_BusyCounter = 0;
        }
    }
    else if (PowerPCBase->pp_ThisPPCProc)
    {
        PowerPCBase->pp_BusyCounter = 0;
    }

    if (prevTBL)
    {
        ULONG systemLoad = 0;
        ULONG cpuLoad = 0;

        /*
         * THE STATISTICS INTERVAL IS NOT THE GAP BETWEEN EXCEPTIONS, and
         * conflating the two made every ratio below saturate.
         *
         * pp_CurrentTBL is updated at the top of this function, which runs on
         * EVERY exception, while tp_Elapsed, tp_Elapsed2 and tp_Totalelapsed
         * are zeroed only inside the "pp_BusyCounter == 0" block -- many
         * exceptions later. So the counters accumulated over a long period and
         * were divided by a short one: total >> interval, and tp_Busy,
         * tp_CPUusage and tp_Activity all pinned at their 10000 ceiling.
         * prisched's first hardware run showed it plainly -- BOTH tasks
         * reporting cpuusage 10000 and busy 10000, which cannot be true of two
         * tasks at once -- and tp_Desired was then computed from a saturated
         * activity, so the whole priority mechanism was running on inputs that
         * carried no information.
         *
         * The original has no such split: PPC_RESCH_TBL_OLD is written once
         * per ReSchedule call (powerpc.p:5386-5391) and ReSchedule is the
         * function that both measures and zeroes, so its r5 spans exactly the
         * period its counters cover.
         *
         * pp_StartTBL is PPC_RESCH_TBL's slot and had no reader or writer
         * anywhere in lib/ before this, so it is the field for the job.
         */
        ULONG statsInterval = 0;

        if (!(PowerPCBase->pp_BusyCounter))
        {
            if (PowerPCBase->pp_StartTBL)
            {
                statsInterval = currentTBL - PowerPCBase->pp_StartTBL;
            }
            PowerPCBase->pp_StartTBL = currentTBL;
        }

        /*
         * THE PER-PASS RELIEF, powerpc.p:5396-5403, computed ONCE before the
         * walk:
         *
         *     lwz   r7,PPC_MINPRI(r2)
         *     neg.  r0,r7
         *     lwz   r28,PPC_REACTION(r2)
         *     subf. r28,r28,r0        ; r28 = (-MinPri) - Reaction
         *     bge   .noclamp1 / li r28,0
         *
         * so relief = max(0, -MinPri - Reaction). It is zero while the minimum
         * is within Reaction of zero and becomes positive only once the
         * minimum has sunk further than that -- at which point it is added to
         * EVERY task's accumulated penalty and to the minimum itself, dragging
         * the whole scale back up by the same amount. That is what keeps the
         * numbers bounded without changing any task's position relative to
         * another.
         */
        LONG relief = -(PowerPCBase->pp_LowActivityPriOffset)
                      - PowerPCBase->pp_LowActivityPri;

        if (relief < 0)
        {
            relief = 0;
        }

        struct TaskPtr* currTask = (struct TaskPtr*)PowerPCBase->pp_AllTasks.mlh_Head;
        struct TaskPtr* nextTask;

        while ((nextTask = (struct TaskPtr*)currTask->tptr_Node.ln_Succ) != NULL)
        {
            struct TaskPPC* ppcTask = (struct TaskPPC*)currTask->tptr_Task;

            /*
             * THE ACCOUNTING IS PER TASK, FROM ITS OWN TIMESTAMP, and this
             * block used to add the whole inter-pass interval to whichever
             * bucket matched the task's state AT THE END of it
             * (powerpc.p:5414-5440):
             *
             *     .running   delta = now - tp_Timestamp
             *                tp_Elapsed += delta; tp_Totalelapsed += delta
             *                tp_Timestamp = now
             *     TS_WAIT    tp_Elapsed2 += now - tp_Timestamp2
             *                tp_Timestamp2 = now
             *
             * A TS_READY task gets NOTHING -- it is neither running nor
             * waiting, and charging it the interval is what made these figures
             * meaningless. The old code charged every task the full interval,
             * so a task that ran for a tenth of it and was ready for the rest
             * was recorded as having run for all of it, while the one that
             * actually ran got the same. That is FIXES.md's open item 4: with
             * two tasks spinning flat out the summed load read 1666 against a
             * threshold of 5000, so the load-scaled quantum never engaged.
             */
            if ((ppcTask->tp_Task.tc_State == TS_RUN) || (ppcTask->tp_Task.tc_State == TS_CHANGING))
            {
                ULONG delta = currentTBL - ppcTask->tp_Timestamp;

                ppcTask->tp_Elapsed += delta;
                ppcTask->tp_Totalelapsed += delta;
                ppcTask->tp_Timestamp = currentTBL;
            }
            else if (ppcTask->tp_Task.tc_State == TS_WAIT)
            {
                ppcTask->tp_Elapsed2 += currentTBL - ppcTask->tp_Timestamp2;
                ppcTask->tp_Timestamp2 = currentTBL;
            }

            if (!(PowerPCBase->pp_BusyCounter))
            {
                ULONG elapsed2 = ppcTask->tp_Elapsed2;
                ULONG total = ppcTask->tp_Totalelapsed;

                /*
                 * ALL THREE RATIOS ARE BUILT FROM tp_Totalelapsed, NOT
                 * tp_Elapsed, powerpc.p:5428-5452. tp_Elapsed is the quantum
                 * counter and the original uses it in none of them:
                 *
                 *     .cont   mr r3,r7              ; r7 = TOTALELAPSED
                 *     .cont1  add r0,r11,r7         ; elapsed2 + TOTALELAPSED
                 *             srawi r31,r7,10       ; TOTALELAPSED >> 10
                 *             srawi r0,r0,10
                 *             mulli r31,r31,10000
                 *             tstw r0 / beq .zero / divwu r0,r31,r0
                 *
                 * so activity is run-time over (run-time + wait-time). This
                 * library divided tp_Elapsed by (tp_Elapsed + tp_Elapsed2),
                 * which is the same shape over a counter that the scheduler
                 * resets on every quantum -- a ratio of whatever happened
                 * since the last reset, not of the task's life.
                 */
                ULONG activity = (elapsed2 + total) >> 10;
                ULONG totelps = (total >> 10) * 10000;

                if (activity)
                {
                    activity = totelps / activity;
                }

                ppcTask->tp_Activity = activity;

                /*
                 * tp_Desired, FIXES.md item 18, per powerpc.p:5460-5468:
                 *
                 *     addi  r29,r29,PRI_OFFSET
                 *     lwz   r7,TASKPPC_NICE(r4)
                 *     addi  r31,r7,NICE_RANGE/2
                 *     slwi  r31,r31,2
                 *     lwzx  r31,r7,r31
                 *     srwi  r31,r31,8
                 *     slwi  r7,r29,16
                 *     divwu r0,r7,r31
                 *
                 * It was "= 0; //from NICE table TBI" at
                 * functionsppc.c:553. The nice value is clamped to the
                 * table's range here as well as in mySetNiceValue, because
                 * tp_Nice is also inherited from the parent task at
                 * functionsppc.c:417 and indexing this table out of range
                 * would read whatever follows it.
                 */
                if ((PowerPCBase->pp_NICETable) && (PowerPCBase->pp_ThisPPCProc))
                {
                    const ULONG* niceTab = (const ULONG*)PowerPCBase->pp_NICETable;
                    LONG  nice = (LONG)ppcTask->tp_Nice;
                    ULONG weight;

                    if (nice < -(NICE_RANGE / 2))
                    {
                        nice = -(NICE_RANGE / 2);
                    }
                    else if (nice > (NICE_RANGE / 2))
                    {
                        nice = (NICE_RANGE / 2);
                    }

                    weight = niceTab[nice + (NICE_RANGE / 2)] >> 8;

                    if (weight)
                    {
                        ppcTask->tp_Desired = ((activity + PRI_OFFSET) << 16) / weight;
                    }
                }

                /*
                 * THE DENOMINATOR OF BOTH OF THESE IS THE INTERVAL BETWEEN
                 * PASSES, NOT THE TASK'S OWN TOTAL, powerpc.p:5471-5504. r5 is
                 * "now - PPC_RESCH_TBL_OLD", computed at the top of ReSchedule
                 * (:5386-5391), which is cpuTime here:
                 *
                 *     srawi r0,r5,10        ; interval >> 10
                 *     srawi r11,r11,10      ; elapsed2 >> 10
                 *     subf. r11,r11,r0      ; interval - wait
                 *     bgt .notneg2 / li r11,0
                 *     mulli r11,r11,10000
                 *     divwu r11,r11,r0      ; busy  = (iv - wait) / iv
                 *   ...
                 *     srawi r11,r5,10
                 *     srawi r0,r3,10        ; TOTALELAPSED >> 10
                 *     mulli r0,r0,10000
                 *     divwu r7,r0,r11       ; usage = run-time / iv
                 *
                 * so tp_Busy is the fraction of the INTERVAL the task was not
                 * waiting and tp_CPUusage the fraction it actually ran. Both
                 * are per-interval and both are therefore bounded and
                 * comparable between tasks, which is what makes summing them
                 * into pp_SystemLoad and pp_CPULoad meaningful. This library
                 * divided by the task's own tp_Totalelapsed, so each task's
                 * figure was scaled by its own history: that is why two tasks
                 * spinning flat out summed to 1666 instead of near 10000.
                 *
                 * The guard stays. cpuTime can be under the 1024-tick
                 * granularity of these shifts, and divwu by zero does not trap
                 * on PowerPC -- it returns an undefined result, which is how
                 * the unguarded tp_Busy division produced garbage in silence
                 * before 57984e9. cpuUsage is also declared INSIDE this loop:
                 * it was outside it, assigned only when the divisor was
                 * non-zero and written unconditionally, so a task with nothing
                 * to measure had the previous task's figure written into its
                 * tp_CPUusage and cpuLoad counted it twice.
                 */
                ULONG interval10 = statsInterval >> 10;
                ULONG cpuUsage = 0;
                LONG  busy = (LONG)interval10 - (LONG)(elapsed2 >> 10);

                if (busy < 0)
                {
                    busy = 0;
                }

                if (interval10)
                {
                    busy = (busy * 10000) / (LONG)interval10;
                    cpuUsage = totelps / interval10;
                }
                else
                {
                    busy = 0;
                }

                ppcTask->tp_Busy = busy;

                systemLoad += busy;

                if (cpuUsage > 10000)
                {
                   cpuUsage = 10000;
                }

                ppcTask->tp_CPUusage = cpuUsage;

                cpuLoad += cpuUsage;

                ppcTask->tp_Elapsed = 0;
                ppcTask->tp_Elapsed2 = 0;
                ppcTask->tp_Totalelapsed = 0;
            }
            currTask = nextTask;
        }

        /*
         * THE QUANTUM, FIXES.md item 18, per powerpc.p:5550-5569:
         *
         *     liw   r3,RESCH_DEFAULT
         *     li    r0,100
         *     divwu r0,r12,r0          ; r12 = the summed tp_Busy
         *     add   r0,r0,r0
         *     cmpwi r0,100 / bgt / li r0,100
         *     divwu r3,r3,r0
         *     mulli r0,r3,100
         *     cmplw r0,MIN_TICKS / bgt / liw r0,MIN_TICKS
         *     stw   r0,TASKPPC_QUANTUM(r4)
         *
         * So the slice is UNIFORM across tasks and scaled by SYSTEM load, not
         * by the task's own share -- nice is loaded in that loop but only for
         * debug output. Under load the quantum shrinks towards a floor.
         *
         * THE BASE AND FLOOR ARE SCALED BY BUS CLOCK, NOT TAKEN RAW. The
         * original's RESCH_DEFAULT and MIN_TICKS are tick COUNTS and the
         * decrementer runs at bus/4, so its own comments -- "about 6 ms" and
         * "at least 1.5 ms" -- hold only for a 66 MHz bus:
         *
         *                     ticks    66 bus   100 bus   E300
         *     RESCH_DEFAULT  100000    6.00ms   4.00ms    1.50ms
         *     MIN_TICKS       25000    1.50ms   1.00ms    0.38ms
         *
         * which fits WarpOS having run only on Phase5 603e/604e boards. This
         * library supports three bus clocks and already normalises for them:
         * QUANTUM_100, QUANTUM_66 and QUANTUM_E300 are 500000, 333333 and
         * 1333333 ticks, and every one of those is exactly 20.00 ms.
         *
         * So the base is pp_StdQuantum -- 20 ms on any board, the library's
         * own calibration -- and the floor is 3/40 of it, which is the
         * original's 1.5 ms expressed as a ratio. Taking the raw counts gave
         * 4 ms on a 100 MHz board and a 0.38 ms floor on an E300, about 2600
         * preemptions a second.
         *
         * Before item 18 every task got the fixed pp_StdQuantum and it never
         * varied (functionsppc.c:551). The slice now runs from 20 ms idle down
         * to 1.5 ms under load.
         */
        if ((!(PowerPCBase->pp_BusyCounter)) && (PowerPCBase->pp_ThisPPCProc))
        {
            ULONG base = PowerPCBase->pp_StdQuantum;
            ULONG floorQuantum = (base / 40) * 3;
            ULONG divisor = (systemLoad / 100) * 2;
            ULONG quantum;

            if (divisor < 100)
            {
                divisor = 100;
            }
            quantum = (base / divisor) * 100;
            if (quantum < floorQuantum)
            {
                quantum = floorQuantum;
            }

            currTask = (struct TaskPtr*)PowerPCBase->pp_AllTasks.mlh_Head;
            while ((nextTask = (struct TaskPtr*)currTask->tptr_Node.ln_Succ) != NULL)
            {
                struct TaskPPC* ppcTask = (struct TaskPPC*)currTask->tptr_Task;

                /*
                 * FOLD THIS PASS'S PENALTY INTO tp_Prioffset AND CLEAR
                 * tp_Priority, powerpc.p:5537-5547:
                 *
                 *     lwz  r0,TASKPPC_PRIORITY(r4)
                 *     lwz  r3,TASKPPC_PRIOFFSET(r4)
                 *     add  r0,r0,r3
                 *     add. r7,r0,r28         ; + the relief
                 *     blt  .notov            ; NEGATIVE: keep it
                 *     li   r7,0              ; non-negative: clamp to zero
                 *     .notov
                 *     stw  r7,TASKPPC_PRIOFFSET(r4)
                 *     ...
                 *     stwi 0,TASKPPC_PRIORITY(r4)
                 *
                 * NOTE WHICH WAY THE CLAMP GOES: blt SKIPS the "li r7,0", so a
                 * negative sum is kept and a non-negative one becomes zero.
                 * tp_Prioffset is therefore an accumulated NEGATIVE penalty
                 * with an upper bound of zero -- it can never become a bonus.
                 * The sites that cap a task at the ceiling (prirule.h's
                 * priPullToCeiling) may leave it positive in between, and this
                 * is what normalises it again.
                 *
                 * tp_Priority is a per-pass snapshot, not a running total:
                 * priDecay assigns it from tp_Totalelapsed on every switch and
                 * this folds it away and zeroes it.
                 */
                LONG offset = priEffective(ppcTask) + relief;

                if (offset >= 0)
                {
                    offset = 0;
                }
                ppcTask->tp_Prioffset = (ULONG)offset;
                ppcTask->tp_Priority = 0;

                ppcTask->tp_Quantum = quantum;
                currTask = nextTask;
            }

            /*
             * AND THE MINIMUM ITSELF MOVES UP BY THE SAME RELIEF,
             * powerpc.p:5574-5579:
             *
             *     lwz r3,PPC_MINPRI(r2) / add r3,r3,r28 / stw r3,PPC_MINPRI(r2)
             *
             * which drives pp_LowActivityPriOffset back towards
             * -pp_LowActivityPri and holds it there: once the minimum is
             * exactly that far below zero the relief computes as zero and the
             * scale stops moving. Every task's penalty was relieved by this
             * same amount in the loop above, so no task's position relative to
             * another changes -- only the absolute numbers shrink.
             */
            PowerPCBase->pp_LowActivityPriOffset += relief;
        }

        if (!(PowerPCBase->pp_BusyCounter))
        {
            PowerPCBase->pp_BusyCounter = 1;        //not due; 0 is due, set above
            PowerPCBase->pp_SystemLoad = systemLoad;
            PowerPCBase->pp_CPULoad = cpuLoad;
        }

    }
    return;
}

static void priMarkRunning(struct TaskPPC* task)
{
    task->tp_Timestamp = getTBL();
}

static void priLeaveRun(struct PrivatePPCBase* PowerPCBase, struct TaskPPC* task)
{
    ULONG delta = getTBL() - task->tp_Timestamp;

    task->tp_Elapsed += delta;
    task->tp_Totalelapsed += delta;

    if (task->tp_Quantum <= task->tp_Elapsed)
    {
        task->tp_Elapsed = 0;
    }

    priDecay(task);
    priLowerMinimum(PowerPCBase, task);
}

static LONG priShouldSwitch(struct PrivatePPCBase* PowerPCBase, struct TaskPPC* curr)
{
    struct TaskPPC* head = (struct TaskPPC*)PowerPCBase->pp_ReadyTasks.mlh_Head;
    LONG  ready = !priListEmpty(&PowerPCBase->pp_ReadyTasks);
    ULONG now   = getTBL();
    ULONG delta = now - curr->tp_Timestamp;

    if ((ready) && (head->tp_Flags & TASKPPCF_ATOMIC))
    {
        return 1;
    }

    if ((curr->tp_Elapsed + delta) > curr->tp_Quantum)
    {
        if (ready)
        {
            return 1;
        }

        curr->tp_Totalelapsed += delta;
        priDecay(curr);
        curr->tp_Timestamp = now;
        curr->tp_Elapsed = 0;
        return 0;
    }

    if (!ready)
    {
        return 0;
    }

    return (priEffective(head) > priEffective(curr));
}

void DispatchPPC(struct PrivatePPCBase* PowerPCBase, struct MsgFrame* myFrame)
{
    struct NewTask* newTask = (struct NewTask*)myFrame->mf_Arg[0];

    PowerPCBase->pp_IdUsrTasks += 1;

    newTask->nt_Task.pt_Task.tp_Id = PowerPCBase->pp_IdUsrTasks;
    newTask->nt_Task.pt_Task.tp_PowerPCBase = PowerPCBase;

    /*
     * T12, REVIEW-LIB.md: THE NEW TASK GETS A QUANTUM. The 68k side zeroes this block
     * (myCRunPPC, functions68k.c) and CreateTaskPPC stores pp_StdQuantum in the field
     * (functionsppc.c), but this path stored none, so a task started by a 68k program's first
     * RunPPC kept 0 until CPUStats' next pass that sets quanta, up to 24 passes: the decrementer
     * arm skips a task whose quantum is 0 and priShouldSwitch reads its slice as used at once.
     * WarpOS stores RESCH_NEWTASK in every task it makes (powerpc.p:9328) and 17.13b stores
     * sonnet_Quantum (ppcfunctions.p:5284-5285), both in the task's own creation.
     */
    newTask->nt_Task.pt_Task.tp_Quantum = PowerPCBase->pp_StdQuantum;

    newTask->nt_Task.pt_Task.tp_Task.tc_Node.ln_Type = NT_PPCTASK;
    newTask->nt_Task.pt_Task.tp_Task.tc_State = TS_RUN;
    newTask->nt_Task.pt_Task.tp_ContextMem = &newTask->nt_Context;
    newTask->nt_Task.pt_Task.tp_BATStorage = &newTask->nt_BatStore;
    newTask->nt_Task.pt_Task.tp_Link.tl_Task = newTask;
    newTask->nt_Task.pt_Task.tp_Link.tl_Sig = 0xfff;
    newTask->nt_Task.pt_Task.tp_StackMem = (APTR)(myFrame->mf_Arg[0] + 2048);
    newTask->nt_Task.pt_Mirror68K = (struct Task*)myFrame->mf_Arg[2];
    newTask->nt_Task.pt_MirrorPort = myFrame->mf_MirrorPort;
    newTask->nt_Task.pt_Task.tp_Task.tc_Node.ln_Name = (APTR)&newTask->nt_Name;
    newTask->nt_Task.pt_Task.tp_StackSize = (ULONG)myFrame->mf_Message.mn_Node.ln_Name;
    newTask->nt_Task.pt_Task.tp_Task.tc_SPLower = newTask->nt_Task.pt_Task.tp_StackMem;
    newTask->nt_Task.pt_Task.tp_Task.tc_SPUpper = (APTR)((ULONG)newTask->nt_Task.pt_Task.tp_StackMem + newTask->nt_Task.pt_Task.tp_StackSize);
    newTask->nt_Task.pt_Task.tp_Task.tc_SPReg   = (APTR)((ULONG)newTask->nt_Task.pt_Task.tp_Task.tc_SPUpper - 32);

    L_NewListPPC(PowerPCBase, (struct List*)&newTask->nt_Task.pt_Task.tp_Task.tc_MemEntry);
    newTask->nt_Task.pt_Task.tp_Task.tc_SigAlloc = myFrame->mf_Arg[1];
    PowerPCBase->pp_ThisPPCProc = (struct TaskPPC*)newTask;

    /*
     * STAMP IT AS RUNNING HERE TOO. This is the other place a task becomes
     * TS_RUN, and priLeaveRun charges it "now - tp_Timestamp" when it next
     * leaves the CPU. CreateTaskPPC leaves tp_Timestamp zero, so without this
     * the first task dispatched from the 68k side is charged the whole
     * timebase as CPU time, which drives its tp_Priority hugely negative and
     * takes the running minimum -- and so the ceiling, and every ready task
     * pulled down onto it -- with it. The relief term unwinds that over the
     * next pass, but the distortion is real and avoidable.
     *
     * The original does not need an equivalent because every task it runs has
     * passed through .switch (powerpc.p:4969-4972) first, which stamps it.
     */
    priMarkRunning((struct TaskPPC*)newTask);

    newTask->nt_Task.pt_Task.tp_TaskPtr = &newTask->nt_TaskPtr;
    newTask->nt_TaskPtr.tptr_Task = (struct TaskPPC*)newTask;
    newTask->nt_TaskPtr.tptr_Node.ln_Name = newTask->nt_Task.pt_Task.tp_Task.tc_Node.ln_Name;
    L_AddTailPPC(PowerPCBase, (struct List*)&PowerPCBase->pp_AllTasks, (struct Node*)&newTask->nt_TaskPtr);

    PowerPCBase->pp_NumAllTasks += 1;

    L_NewListPPC(PowerPCBase, (struct List*)&newTask->nt_Task.pt_Task.tp_TaskPools);
    L_NewListPPC(PowerPCBase, (struct List*)&newTask->nt_Port.mp_IntMsg);
    L_NewListPPC(PowerPCBase, (struct List*)&newTask->nt_Port.mp_Port.mp_MsgList);
    newTask->nt_Port.mp_Port.mp_SigBit = SIGB_DOS;
    L_NewListPPC(PowerPCBase, (struct List*)&newTask->nt_Port.mp_Semaphore.ssppc_SS.ss_WaitQueue);
    newTask->nt_Port.mp_Semaphore.ssppc_SS.ss_Owner = NULL;
    newTask->nt_Port.mp_Semaphore.ssppc_SS.ss_NestCount = 0;
    newTask->nt_Port.mp_Semaphore.ssppc_SS.ss_QueueCount = -1;
    newTask->nt_Port.mp_Semaphore.ssppc_reserved = &newTask->nt_SSReserved1;
    newTask->nt_Port.mp_Port.mp_SigTask = newTask;
    newTask->nt_Port.mp_Port.mp_Flags = PA_SIGNAL;
    newTask->nt_Port.mp_Port.mp_Node.ln_Type = NT_MSGPORTPPC;
    newTask->nt_Task.pt_Task.tp_Msgport = &newTask->nt_Port;

    struct iframe* newFrame = (struct iframe*)&newTask->nt_Context;

    newFrame->if_Context.ec_SRR1 = MACHINESTATE_DEFAULT | PowerPCBase->pp_MMUMsr;
#if HAVE_MMU
    MMUInitFrame(PowerPCBase, newFrame);
#endif
    newFrame->if_Context.ec_UPC.ec_SRR0 = *((ULONG*)((ULONG)PowerPCBase + 2 + _LVOStartTask));
    newFrame->if_Context.ec_GPR[1] = (ULONG)newTask->nt_Task.pt_Task.tp_Task.tc_SPReg;
    newFrame->if_Context.ec_GPR[2] = 0;
    newFrame->if_Context.ec_GPR[3] = (ULONG)PowerPCBase;
    newFrame->if_Context.ec_GPR[4] = (ULONG)myFrame;

    ULONG* EndofStack = (APTR)newFrame->if_Context.ec_GPR[1];
    EndofStack[0] = 0; //Clear end of stack chain for SwapStack

    return;
}

void SwitchPPC(struct PrivatePPCBase* PowerPCBase, struct iframe* iframe)
{
    struct TaskPPC* outTask = PowerPCBase->pp_ThisPPCProc;
    struct TaskPPC* currTask = PowerPCBase->pp_ThisPPCProc;
    while (1)
    {
        if (!(currTask))
        {
            if ((currTask = (struct TaskPPC*)L_RemHeadPPC(PowerPCBase, (struct List*)&PowerPCBase->pp_NewTasks)) != NULL)
            {
                DispatchPPC(PowerPCBase, (struct MsgFrame*)currTask);
                break;
            }
            if ((currTask = (struct TaskPPC*)L_RemHeadPPC(PowerPCBase, (struct List*)&PowerPCBase->pp_ReadyTasks)) != NULL)
            {
                currTask->tp_Task.tc_State = TS_RUN;
                priMarkRunning(currTask);
                PowerPCBase->pp_ThisPPCProc = currTask;
                iframe = (struct iframe*)currTask->tp_ContextMem;
                currTask->tp_Task.tc_SPReg = (APTR)iframe->if_Context.ec_GPR[1];
                break;
            }
            break;
        }
        if ((currTask->tp_Task.tc_State == TS_RUN) && (currTask->tp_Flags & TASKPPCF_ATOMIC))
        {
            break;      //R3: a RUNNING atomic task keeps the CPU until it waits or ends -- no switch, not to a new task either -- as WarpOS "bne .done" (powerpc.p:4559-4566), before TS_REMOVED as there (:4569). FIXES.md "CODE REVIEW OF lib/"
        }
        if (currTask->tp_Task.tc_State == TS_REMOVED)
        {
            KFPUDisown(PowerPCBase, currTask);
            L_AddTailPPC(PowerPCBase, (struct List*)&PowerPCBase->pp_RemovedTasks, (struct Node*)currTask);
            if (currTask->tp_Link.tl_Used)  //a handler's queued signal, off before its memory goes
            {
                L_RemovePPC(PowerPCBase, (struct Node*)&currTask->tp_Link);
                currTask->tp_Link.tl_Used = 0;
            }
            currTask = NULL;
            PowerPCBase->pp_ThisPPCProc = currTask;
            iframe->if_Context.ec_SRR1 = MACHINESTATE_DEFAULT | PowerPCBase->pp_MMUMsr;
            iframe->if_Context.ec_UPC.ec_SRR0 = 0; //(PowerPCBase->pp_PPCMemBase) + OFFSET_SYSMEM;
            // ???
        }
        else if (currTask->tp_Task.tc_State == TS_CHANGING)
        {
            /*
                The signal it is about to wait for may have come in after WaitPPC
                tested tc_SigRecvd and before it stored TS_CHANGING: HandleMsgs set
                TS_RUN, which WaitPPC then overwrote. Parked now, the task would only
                be woken by the next TaskCheck, up to a quantum later. Keep it running.
            */
            if (currTask->tp_Task.tc_SigWait & currTask->tp_Task.tc_SigRecvd)
            {
                currTask->tp_Task.tc_State = TS_RUN;
                break;
            }

            currTask->tp_Task.tc_State = TS_WAIT;
            /*
             * WHEN THE WAIT BEGINS, powerpc.p:4930-4933 "mftbl r4 /
             * stw r4,TASKPPC_TIMESTAMP2(r5)". ReSchedule charges the time
             * since this stamp to tp_Elapsed2 (:5434-5439), which is the
             * denominator of tp_Activity -- without it a task that waits
             * looks as though it never waited.
             *
             * The WAIT list stays on plain EnqueuePPC: the original uses
             * EnqueuePPC here (:4934-4936) and EnqueueTask only for the READY
             * list, so the priority rule applies to what competes for the CPU,
             * not to what is parked.
             */
            currTask->tp_Timestamp2 = getTBL();
            //AddTailPPC((struct List*)&PowerPCBase->pp_WaitingTasks, (struct Node*)currTask); //fair
            L_EnqueuePPC(PowerPCBase, (struct List*)&PowerPCBase->pp_WaitingTasks, (struct Node*)currTask);   //priority
            currTask = NULL;
            PowerPCBase->pp_ThisPPCProc = currTask;
        }
        else
        {
            /*
             * A NEW TASK PREEMPTS UNCONDITIONALLY. The original tests the
             * priorities only against the READY head (:4643); a task arriving
             * from the 68k side goes through DispatchPPC either way.
             */
            if ((currTask = (struct TaskPPC*)L_RemHeadPPC(PowerPCBase, (struct List*)&PowerPCBase->pp_NewTasks)) != NULL)
            {
                struct TaskPPC* oldTask = PowerPCBase->pp_ThisPPCProc;
                priLeaveRun(PowerPCBase, oldTask);
                oldTask->tp_Task.tc_State = TS_READY;
                //AddTailPPC((struct List*)&PowerPCBase->pp_ReadyTasks, (struct Node*)oldTask);
                priInsert(PowerPCBase, &PowerPCBase->pp_ReadyTasks, oldTask);
                DispatchPPC(PowerPCBase, (struct MsgFrame*)currTask);
            }
            /*
             * OTHERWISE THE PRIORITY RULE DECIDES, and the ready head is only
             * REMOVED once it has won -- the old code called RemHeadPPC to
             * find out whether anything was there, which commits to the switch
             * before the question is asked.
             *
             * The ready list is enqueued with priInsert, not EnqueuePPC: the
             * original's Schedule uses EnqueueTask here under NEWSCHEDULER
             * (:4918-4921) and EnqueuePPC only in the #else, so the outgoing
             * task is placed by effective priority and capped at the ceiling.
             * EnqueuePPC sorts on ln_Pri, which nothing in the V14 rule
             * writes.
             */
            else if (priShouldSwitch(PowerPCBase, PowerPCBase->pp_ThisPPCProc))
            {
                struct TaskPPC* oldTask = PowerPCBase->pp_ThisPPCProc;

                priLeaveRun(PowerPCBase, oldTask);
                currTask = (struct TaskPPC*)L_RemHeadPPC(PowerPCBase, (struct List*)&PowerPCBase->pp_ReadyTasks);
                oldTask->tp_Task.tc_State = TS_READY;
                currTask->tp_Task.tc_State = TS_RUN;
                priMarkRunning(currTask);
                //AddTailPPC((struct List*)&PowerPCBase->pp_ReadyTasks, (struct Node*)oldTask);
                priInsert(PowerPCBase, &PowerPCBase->pp_ReadyTasks, oldTask);
                PowerPCBase->pp_ThisPPCProc = currTask;
                iframe = (struct iframe*)currTask->tp_ContextMem;
                currTask->tp_Task.tc_SPReg = (APTR)iframe->if_Context.ec_GPR[1];
            }
            break;
        }
    }

    {
        struct TaskPPC* inTask = PowerPCBase->pp_ThisPPCProc;

        /*
         * THE INSTRUMENTATION THAT SETTLED THIS IS GONE, and this note is
         * what it established. Between 20 and 21 Oct 2026 this block also
         * wrote three fields that tasksPPC.h calls free space for debuggers
         * -- tp_DebugData at :39 (SwitchPPC entries in the high half, actual
         * task changes in the low half), tp_Timestamp at :42 (the library's
         * own tc_Switch count, with the tc_Flags byte it read in the top 8
         * bits) and tp_Timestamp2 at :43 (the outTask pointer) -- so that
         * tests/taskhook could compare the library's view against its own.
         *
         * It proved the gate and the hooks below correct: 5 calls per task
         * over the spin, flags 0xc0 and 0xc1, and outTask pointers matching
         * the test's own me and other exactly. The apparent "one hook call"
         * that prompted it was tests/taskhook.s counting with "addi r0,r0,1",
         * where an rA of r0 is the literal zero, so it stored 1 every time.
         *
         * Removed with taskhook at 6/6 PASS (commit 57984e9); its checks 1-6
         * never read these fields. The library writes none of the three now
         * and accounts from pp_CurrentTBL, where the original keeps per-task
         * timestamps -- a remaining difference, not a defect.
         */
        if (inTask != outTask)
        {
            /*
             * tc_Switch's r2 IS A DELIBERATE DIVERGENCE, FIXES.md item 3, and
             * this comment is here so it is not "fixed" later.
             *
             * The original passes THE KERNEL'S OWN BASE: "mfsprg r2,3" at
             * powerpc.p:4749, where SPRG3 holds the base the kernel addresses
             * itself through -- it uses r2 as that base everywhere
             * ("lwz r28,PPC_REACTION(r2)") and stashes it in SPRG3 across the
             * sleep transition (:4585, :4950). This library passes getR2(),
             * which is the INTERRUPTED TASK'S r2: kernel.s:84-89 never reloads
             * r2 before "bl _Exception_Entry", so the whole exception path
             * runs with it still live.
             *
             * THE LIBRARY ITSELF DOES NOT CARE. None of the four PPC C files
             * has a single file-scope variable -- every function takes
             * PowerPCBase in r3 and reaches everything through it, and the
             * only tables are the PC-relative assembler ones in setupppc.s --
             * so there is no data for r2 to address. The PPC options carry no
             * -sc either (build.ps1, "+warpos -c99 -O2 -speed").
             *
             * AND NO CONFORMING HOOK CAN CARE, which is what makes this safe
             * rather than merely untested. The original hands tc_Switch the
             * kernel's base, which is not a usable TOC for client code, so any
             * hook must establish its own addressing. iFUSION demonstrably
             * does: recon/asm/tocrecover.s records that "powerpc.library's
             * task switcher enters tc_Launch with r2 UNDEFINED", and
             * ifusion_tc_Launch's FIRST act is to recover its TOC from a data
             * word embedded in its own code through a bl/mflr trick. That
             * reading came from iFUSION's binary, independently of this work.
             *
             * SO THIS IS NOT CHANGED, and the reason is a cost one. Matching
             * the original would mean keeping a kernel base in SPRG3 -- and
             * SPRG3 is in use here as the r0 scratch during exception entry
             * (kernel.s:40, :80), so it would mean re-allocating a register in
             * the path items 9 and 11 just stabilised and that all four tests
             * cover, for no observable gain. The value passed is a live task's
             * r2, never garbage, so there is no crash risk either.
             */
            if ((outTask) && (outTask->tp_Task.tc_Flags & TF_SWITCH) && (outTask->tp_Task.tc_Switch))
            {
                ULONG r2;
                asm volatile("mr %0,2" : "=r"(r2));
                CallTaskHook((APTR)outTask->tp_Task.tc_Switch, r2);
            }

            if ((inTask) && (inTask->tp_Task.tc_Flags & TF_LAUNCH) && (inTask->tp_Task.tc_Launch))
            {
                struct iframe* inFrame = (struct iframe*)inTask->tp_ContextMem;

                CallTaskHook((APTR)inTask->tp_Task.tc_Launch,
                             inFrame->if_Context.ec_GPR[2]);
            }

            /*
             * THE PER-TASK QUANTUM, FIXES.md item 18, applied here rather than
             * in Exception_Entry. This point is safe where that one was not:
             * the scheduler has just taken inTask off a list and set it
             * TS_RUN, so the structure is known good, whereas Exception_Entry
             * runs on every exception including init's and crashed when it
             * dereferenced pp_ThisPPCProc there.
             *
             * CPUStats derives tp_Quantum from system load. Until it first
             * runs, tp_Quantum holds the pp_StdQuantum CreateTaskPPC gave it
             * (functionsppc.c:551), so the untouched path is the old
             * behaviour. A zero is ignored rather than armed.
             */
            /*
             * THE DECREMENTER GETS THE REMAINING SLICE, NOT THE WHOLE
             * QUANTUM, and it is a MINIMUM. powerpc.p:4973-4980 on the launch
             * path:
             *
             *     lwz   r4,TASKPPC_QUANTUM(r3)
             *     lwz   r6,TASKPPC_ELAPSED(r3)
             *     subf  r4,r6,r4            ; remaining = quantum - elapsed
             *     lwz   r6,PPC_DELAY(r2)
             *     cmplw r4,r6 / bgt .timeok
             *     stw   r4,PPC_DELAY(r2)    ; PPC_DELAY = min(PPC_DELAY, rem)
             *
             * This library assigned the full tp_Quantum, so a task that had
             * already used part of its slice got a whole fresh one every time
             * it was rescheduled -- the slice was never actually enforced.
             *
             * pp_Quantum is PPC_DELAY and Exception_Entry resets it to
             * pp_StdQuantum on entry (:47), so taking the minimum here is what
             * makes it the earliest pending deadline. FIXES.md item 2 is the
             * other half of that: the original also walks the decrementer list
             * and shortens the same field for a timed exception handler, which
             * this library still does not do.
             */
            if ((inTask) && (inTask->tp_Quantum))
            {
                ULONG remaining = inTask->tp_Quantum;

                if (remaining > inTask->tp_Elapsed)
                {
                    remaining -= inTask->tp_Elapsed;
                }

                if (remaining < PowerPCBase->pp_Quantum)
                {
                    PowerPCBase->pp_Quantum = remaining;
                }
            }
        }
    }

    return;
}

static ULONG decShorten(struct PrivatePPCBase* PowerPCBase, ULONG decValue)
{
    struct MinNode* node = PowerPCBase->pp_ExcDecrementer.mlh_Head;
    struct MinNode* next;

    while ((next = node->mln_Succ) != NULL)
    {
        struct ExcData* eData = (struct ExcData*)node;
        ULONG* deadline = (ULONG*)eData->ed_TimeBasePtr;

        if ((deadline) && (eData->ed_TimeBaseLower != deadline[1]))
        {
            ULONG nowLower = getTBL();
            ULONG waitLower = deadline[1] - nowLower;
            LONG  waitUpper = (LONG)(deadline[0] - getTBU()
                                     - ((deadline[1] < nowLower) ? 1 : 0));

            if (waitUpper <= 0)
            {
                if (waitUpper < 0)
                {
                    waitLower = 0;          /* the deadline has already passed */
                }
                if (waitLower < decValue)
                {
                    decValue = waitLower;
                }
            }
        }
        node = next;
    }

    if (decValue < MINDEC)
    {
        decValue = MINDEC;
    }

    return decValue;
}

static void decAfterExternal(struct PrivatePPCBase* PowerPCBase, struct TaskPPC* taskAtEntry)
{
    ULONG want = decShorten(PowerPCBase, PowerPCBase->pp_Quantum);

    if (PowerPCBase->pp_ThisPPCProc == taskAtEntry)
    {
        LONG left = (LONG)getDEC();

        if ((left <= 0) || (want >= (ULONG)left))
        {
            return;
        }
    }
    setDEC(want);
}

/*
    Returns non-zero when the instruction cache has to be flushed before the
    rfi, see the end of this function.
*/
ULONG Exception_Entry(struct PrivatePPCBase * PowerPCBase, struct iframe *iframe)
{
    PowerPCBase->pp_ExceptionMode = -1;

#if HAVE_MMU
    /*
        A page fault goes straight back to the faulting instruction: no time slice is
        restarted and, with no task running, the interrupted code resumes (the boot tests
        in Start()) instead of a fresh idle frame.
    */
    if (((iframe->if_Context.ec_ExcID & 0xfff0) == VEC_DATASTORAGE && MMUDataFault(PowerPCBase, iframe)) ||
        ((iframe->if_Context.ec_ExcID & 0xfff0) == VEC_INSTSTORAGE && MMUInstFault(PowerPCBase, iframe)))
    {
        PowerPCBase->pp_ExceptionMode = 0;
        return 0;
    }

    /* The interrupted task's MMU state into its frame, a handler may change it there (ppc/mmu.c) */
    if (PowerPCBase->pp_MMUMsr)
        MMUSaveState(PowerPCBase, iframe);
#endif

    /* the task running at entry, so that the exit of an external interrupt can tell whether one was switched in (T1); only the pointer is read */
    struct TaskPPC* taskAtEntry = PowerPCBase->pp_ThisPPCProc;

    /* set when a system call ran the scheduler (SC_CAUSEINT), see the decrementer below */
    BOOL scheduledInSC = FALSE;

    PowerPCBase->pp_Quantum = PowerPCBase->pp_StdQuantum;

    /* Get the vector we are in, recaltulate the fields to match what's expected */
    ULONG ExceptionVector = iframe->if_Context.ec_ExcID & 0xfff0;
    iframe->if_ExcNum = ExceptionVector >> 8;
    iframe->if_Context.ec_ExcID = 1 << iframe->if_ExcNum;

    switch(ExceptionVector)
    {
        case VEC_EXTERNAL:
        {
            struct MsgFrame* msgFrame;

            /* CausePPCInterrupt from the 68k: its flag was stored before the kick */
            lwsync();
            if (PowerPCBase->pp_ExternalInt68K)
            {
                PowerPCBase->pp_ExternalInt68K = 0;
                /* ec_ExcID is already EXCF_INTERRUPT (vector 0x500) */
                CommonExcHandler(PowerPCBase, iframe, (struct List*)&PowerPCBase->pp_ExcInterrupt);
            }

            while ((msgFrame = KGetMsgFramePPC(PowerPCBase)) != NULL)
            {
                L_AddTailPPC(PowerPCBase, (struct List*)&PowerPCBase->pp_MsgQueue, (struct Node*)msgFrame);
            }

            CPUStats(PowerPCBase);

            UBYTE* currAddress = (UBYTE*)iframe->if_Context.ec_UPC.ec_SRR0;
            if ((PowerPCBase->pp_LowerLimit <= currAddress) && (currAddress < PowerPCBase->pp_UpperLimit))
            {
                PowerPCBase->pp_Quantum = 0x1000;
                break;
            }
            
            if ((PowerPCBase->pp_Mutex) || (PowerPCBase->pp_FlagForbid))
            {
                PowerPCBase->pp_Quantum = 0x1000;
                break;
            }

            struct TaskPPC* currTask = PowerPCBase->pp_ThisPPCProc;

            if (currTask)
            {
                if (currTask->tp_Task.tc_State == TS_ATOMIC)            //never true: no tc_State write in lib/ stores TS_ATOMIC; a running atomic task is kept in SwitchPPC, as WarpOS (R3)
                {
                    break;
                }
            }

            HandleDeferred(PowerPCBase);    //what a handler left: FIXES.md "#1 PART B DESIGNED"
            HandleMsgs(PowerPCBase);
            TaskCheck(PowerPCBase);
            SwitchPPC(PowerPCBase, iframe);
            break;
            
        }

        case VEC_PROGRAM:
        {
            extern UBYTE SuperLocation[];

            /*
                Super() is recognised by the address of the mfpvr in SuperTrap
                alone. r0 = 0 is the key SuperTrap returns through "mr r3,r0".
            */
            if (iframe->if_Context.ec_UPC.ec_SRR0 == (ULONG)SuperLocation) {
                iframe->if_Context.ec_UPC.ec_SRR0 += 4;
                iframe->if_Context.ec_SRR1 &= ~MSR_PR;
                iframe->if_Context.ec_GPR[0] = 0;
            }
            else {
                CommonExcHandler(PowerPCBase, iframe, (struct List*)&PowerPCBase->pp_ExcProgram);
            }
            
            break;
        }

        case VEC_DECREMENTER:
        {
            CommonExcHandler(PowerPCBase, iframe, (struct List*)&PowerPCBase->pp_ExcDecrementer);

            /*
                CauseInterrupt no longer goes through the decrementer: it runs the
                EXCF_INTERRUPT handlers from a system call (SC_CAUSEINT, below).
            */

            CPUStats(PowerPCBase);

            UBYTE* currAddress = (UBYTE*)iframe->if_Context.ec_UPC.ec_SRR0;
            if ((PowerPCBase->pp_LowerLimit <= currAddress) && (currAddress < PowerPCBase->pp_UpperLimit))
            {
                PowerPCBase->pp_Quantum = 0x1000;
                break;
            }

            /*
             * T6: THE TWO MOVES BELOW COME AFTER THE WINDOW TEST ABOVE. The
             * moves are not interrupted themselves (an exception runs with
             * EE off); what was not protected is the code they interrupt.
             * LinkExcList (supportppc.c, one insert per entry of a
             * SetExcHandler) and RemExcHandler (functionsppc.c) put an entry
             * on pp_ReadyExc or pp_RemovedExc with myAddHeadPPC, in user mode
             * with EE on, under pp_Mutex. As written, myAddHeadPPC points the
             * list head at the new node BEFORE it sets the node's own links
             * (functionsppc.c). pp_Mutex is a flag and not an interrupt mask:
             * this arm tests it below, to keep a task switch away, after these
             * loops. So a decrementer that landed between those stores ran the
             * loops on a list whose head was a node with no links yet, and
             * RemHeadPPC followed them. The window above is the code between
             * the jump-table targets of InsertPPC and FindNamePPC
             * (pp_LowerLimit and pp_UpperLimit, setupppc.c), which holds
             * myAddHeadPPC: it is how this arm tells that the interrupted
             * code is inside a list function, and the loops ran ahead of it.
             * A caller outside the window has its entries moved at this tick,
             * as before; one inside it at the next, 0x1000 timebase ticks on
             * (the quantum set above). The moves stay AHEAD of the mutex and
             * Forbid test below, so that a SetExcHandler or RemExcHandler that
             * holds pp_Mutex, or runs under Forbid, still has its entries
             * moved and its wait for EXCF_ACTIVE ends.
             * 17.13b has the same order and the same exposure: its AddHeadPPC
             * stores the head first (ppcfunctions.p:598-603) and its moves
             * (setupppc.p:4316 and :4423) come before .StartQ (:2766-2780), which
             * loads the atomic flag (:2768) and the window limits (:2774, :2778);
             * a search of the whole 17.13b tree finds no other load of either,
             * and every other use of the flag is a lock or unlock call
             * (ppcfunctions.p, 90 sites, AtomicTest and AtomicDone). WarpOS
             * tests FORBID first (powerpc.p:4187-4220) and inserts under FORBID
             * (powerpc.p:11425-11428, :11480-11484). tests/excstage.
             */
            struct ExcData* eData;

            while ((eData = (struct ExcData*)L_RemHeadPPC(PowerPCBase, (struct List*)&PowerPCBase->pp_ReadyExc)) != NULL)
            {
                if (eData->ed_ExcID & EXCF_MCHECK)
                    L_EnqueuePPC(PowerPCBase, (struct List*)&PowerPCBase->pp_ExcMCheck, (struct Node*)eData);
                if (eData->ed_ExcID & EXCF_DACCESS)
                    L_EnqueuePPC(PowerPCBase, (struct List*)&PowerPCBase->pp_ExcDAccess, (struct Node*)eData);
                if (eData->ed_ExcID & EXCF_IACCESS)
                    L_EnqueuePPC(PowerPCBase, (struct List*)&PowerPCBase->pp_ExcIAccess, (struct Node*)eData);
                if (eData->ed_ExcID & EXCF_INTERRUPT)
                    L_EnqueuePPC(PowerPCBase, (struct List*)&PowerPCBase->pp_ExcInterrupt, (struct Node*)eData);
                if (eData->ed_ExcID & EXCF_ALIGN)
                    L_EnqueuePPC(PowerPCBase, (struct List*)&PowerPCBase->pp_ExcAlign, (struct Node*)eData);
                if (eData->ed_ExcID & EXCF_PROGRAM)
                    L_EnqueuePPC(PowerPCBase, (struct List*)&PowerPCBase->pp_ExcProgram, (struct Node*)eData);
                if (eData->ed_ExcID & EXCF_FPUN)
                    L_EnqueuePPC(PowerPCBase, (struct List*)&PowerPCBase->pp_ExcFPUn, (struct Node*)eData);
                if (eData->ed_ExcID & EXCF_DECREMENTER)
                    L_EnqueuePPC(PowerPCBase, (struct List*)&PowerPCBase->pp_ExcDecrementer, (struct Node*)eData);
                if (eData->ed_ExcID & EXCF_SC)
                    L_EnqueuePPC(PowerPCBase, (struct List*)&PowerPCBase->pp_ExcSystemCall, (struct Node*)eData);
                if (eData->ed_ExcID & EXCF_TRACE)
                    L_EnqueuePPC(PowerPCBase, (struct List*)&PowerPCBase->pp_ExcTrace, (struct Node*)eData);
                if (eData->ed_ExcID & EXCF_PERFMON)
                    L_EnqueuePPC(PowerPCBase, (struct List*)&PowerPCBase->pp_ExcPerfMon, (struct Node*)eData);
                if (eData->ed_ExcID & EXCF_IABR)
                    L_EnqueuePPC(PowerPCBase, (struct List*)&PowerPCBase->pp_ExcIABR, (struct Node*)eData);
                eData->ed_Flags |= EXCF_ACTIVE;
            }

            while ((eData = (struct ExcData*)L_RemHeadPPC(PowerPCBase, (struct List*)&PowerPCBase->pp_RemovedExc)) != NULL)
            {
                ULONG nodeAddr = (ULONG)&eData->ed_LastExc;
                for (int i=0; i<12; i++)
                {
                    nodeAddr += 4;
                    ULONG actNode = *((ULONG*)(nodeAddr));
                    if (actNode)
                    {
                        L_RemovePPC(PowerPCBase, (struct Node*)actNode);
                    }
                }
                struct ExcData* lastExc = eData->ed_LastExc;
                lastExc->ed_Flags &= ~EXCF_ACTIVE;
            }

            if ((PowerPCBase->pp_Mutex) || (PowerPCBase->pp_FlagForbid))
            {
                PowerPCBase->pp_Quantum = 0x1000;
                break;
            }

            struct TaskPPC* currTask = PowerPCBase->pp_ThisPPCProc;

            if (currTask)
            {
                if (currTask->tp_Task.tc_State == TS_ATOMIC)            //never true: no tc_State write in lib/ stores TS_ATOMIC; a running atomic task is kept in SwitchPPC, as WarpOS (R3)
                {
                    break;
                }
            }

            HandleDeferred(PowerPCBase);    //what a handler left: FIXES.md "#1 PART B DESIGNED"
            HandleMsgs(PowerPCBase);
            TaskCheck(PowerPCBase);
            SwitchPPC(PowerPCBase, iframe);
            break;
        }

        case VEC_SYSTEMCALL:
        {
            ULONG scReg = iframe->if_Context.ec_GPR[3];

            if ((scReg == 0) || (scReg & 3) ||
                ((scReg == HOSTSERV_MAGIC_R3) &&
                 (iframe->if_Context.ec_GPR[4] == HOSTSERV_MAGIC_R4)))
            {
                CommonExcHandler(PowerPCBase, iframe, (struct List*)&PowerPCBase->pp_ExcSystemCall);
                break;
            }

            struct SysCall* sc = (struct SysCall*)scReg;

            /* the six calls are KSystemCall's, which a handler calls
             * directly (REVIEW-LIB.md K1); r3 comes back as it did: the frame
             * for CREATEMSG and GETMSG, untouched for the other four */
            switch (sc->sc_Function)
            {
                case SC_CREATEMSG:
                case SC_GETMSG:
                {
                    iframe->if_Context.ec_GPR[3] = KSystemCall(PowerPCBase, sc);
                    break;
                }
                case SC_SENDMSG:
                case SC_FREEMSG:
                case SC_SETCACHE:
                case SC_GETCPUSTATE:
                case SC_FPUDISOWN:
                {
                    KSystemCall(PowerPCBase, sc);
                    break;
                }
                case SC_CAUSEINT:
                {
                    /*
                        CauseInterrupt: the EXCF_INTERRUPT handlers see the ID they
                        asked for, as on the decrementer path of WarpOS. A handler that
                        signalled a task is acted on here, as after an external
                        interrupt, unless the caller holds the mutex or Forbid.
                    */
                    iframe->if_Context.ec_ExcID = EXCF_INTERRUPT;
                    CommonExcHandler(PowerPCBase, iframe, (struct List*)&PowerPCBase->pp_ExcInterrupt);
                    iframe->if_Context.ec_ExcID = EXCF_SC;

                    if (!(PowerPCBase->pp_Mutex) && !(PowerPCBase->pp_FlagForbid))
                    {
                        HandleDeferred(PowerPCBase);
                        HandleMsgs(PowerPCBase);
                        TaskCheck(PowerPCBase);
                        SwitchPPC(PowerPCBase, iframe);
                        scheduledInSC = TRUE;
                    }
                    break;
                }
                default:
                {
                    CommonExcHandler(PowerPCBase, iframe, (struct List*)&PowerPCBase->pp_ExcSystemCall);
                    break;
                }
            }
            break;
        }

        case VEC_DATASTORAGE:
        {
            /* CommonExcHandler leaves the DSI to the caller: ABORT means a handler fixed it */
            if (CommonExcHandler(PowerPCBase, iframe, (struct List*)&PowerPCBase->pp_ExcDAccess) != EXCRETURN_ABORT)
            {
                CommonExcError(PowerPCBase, iframe);
            }
            break;
        }

        case VEC_INSTSTORAGE:
        {
            CommonExcHandler(PowerPCBase, iframe, (struct List*)&PowerPCBase->pp_ExcIAccess);
            break;
        }

        case VEC_ALIGNMENT:
        {
            CommonExcHandler(PowerPCBase, iframe, (struct List*)&PowerPCBase->pp_ExcAlign);
            break;
        }

        case VEC_FPUNAVAILABLE:
        {
            /*
                Lazy FPU: a task that is not pp_FPUOwner runs with MSR[FP] clear, and its
                first FP instruction lands here. The registers become its own (KFPUClaim),
                FP is set in its frame and the instruction runs again. Anything else (eager
                mode, no task, FP already on) goes to the handlers as before.
            */
            if (PowerPCBase->pp_LazyFPU && PowerPCBase->pp_ThisPPCProc &&
                !(iframe->if_Context.ec_SRR1 & MSR_FP))
            {
                KFPUClaim(PowerPCBase, PowerPCBase->pp_ThisPPCProc);
                iframe->if_Context.ec_SRR1 |= MSR_FP;
            }
            else
            {
                CommonExcHandler(PowerPCBase, iframe, (struct List*)&PowerPCBase->pp_ExcFPUn);
            }
            break;
        }

        case VEC_MACHINECHECK:
        {
            CommonExcHandler(PowerPCBase, iframe, (struct List*)&PowerPCBase->pp_ExcMCheck);
            break;
        }

        case VEC_TRACE:
        {
            CommonExcHandler(PowerPCBase, iframe, (struct List*)&PowerPCBase->pp_ExcTrace);
            break;
        }

        default:
        {
            CommonExcError(PowerPCBase, iframe);
            break;
        }
    }

    PowerPCBase->pp_ExceptionMode = 0;

    /*
     * THE DECREMENTER IS PROGRAMMED WHERE WarpOS PROGRAMS IT AND NOWHERE ELSE:
     * at the end of the decrementer exception, after the scheduler and the
     * DEC handler list (powerpc.p:5315), and in the external interrupt, where
     * WarpOS forces a reschedule with "mtdec 0" (powerpc.p:5769, :5802) and
     * this library switches tasks itself (SwitchPPC above). Those are the
     * only two cases that switch tasks. Every other exception leaves DEC
     * counting. Until 24 Oct 2026 it was set here after ALL of them, from the
     * pp_StdQuantum Exception_Entry puts back first, so every exception
     * restarted the time slice: a task taking exceptions faster than its
     * quantum was never preempted and no timed handler ran -- iFUSION's guest
     * traps on every privileged instruction -- and a handler's own DEC write
     * was thrown away: iFUSION's mtdec emulation sets DEC to 100 at 0x01DDAC
     * to be called back. FIXES.md "STAGE 5".
     *
     * T1: the external interrupt no longer restarts the slice. A decrementer
     * exception writes the next slice as ever; an external interrupt that
     * left the same task running only SHORTENS what is left (decAfterExternal,
     * above), and writes the incoming task's slice when one was switched in.
     */
    if (ExceptionVector == VEC_DECREMENTER)
    {
        setDEC(decShorten(PowerPCBase, PowerPCBase->pp_Quantum));
    }
    else if ((ExceptionVector == VEC_EXTERNAL) || scheduledInSC)
    {
        decAfterExternal(PowerPCBase, taskAtEntry);
    }

    /* leaving to idle (from idle, or after the last task waited or crashed): fresh IdleLoop */
    if (!(PowerPCBase->pp_ThisPPCProc))
    {
        ResetIdleFrame(PowerPCBase);
    }
    else if (PowerPCBase->pp_LazyFPU && PowerPCBase->pp_ThisPPCProc != taskAtEntry)
    {
        /* a task was switched in: FP stays on only for the owner, see VEC_FPUNAVAILABLE */
        struct EXCContext *ec = TaskContext(PowerPCBase->pp_ThisPPCProc);

        if (PowerPCBase->pp_ThisPPCProc == PowerPCBase->pp_FPUOwner)
            ec->ec_SRR1 |= MSR_FP;
        else
            ec->ec_SRR1 &= ~MSR_FP;
    }

    /*
        THE I-CACHE (on Emu68: the PPC JIT's translations) IS FLUSHED ONLY WHEN THE
        68k HAS LOADED CODE. Code only changes through dos.library's LoadSeg and
        NewLoadSeg, which are patched on the 68k side to set pp_ICacheFlush68K and
        kick the PPC; task switches keep the JIT cache. Code the PPC writes itself
        is the program's business (SetCache(CACHE_ICACHEINV)), as on real hardware.
    */
#if HAVE_MMU
    /* The MMU state of the frame that resumes: the task's own, or the library's for idling */
    if (PowerPCBase->pp_MMUMsr)
    {
        struct TaskPPC* task = PowerPCBase->pp_ThisPPCProc;

        MMURestoreState(PowerPCBase, task ? (struct iframe*)task->tp_ContextMem : (struct iframe*)PowerPCBase->pp_iFrame, task);
    }
#endif

    /* cleared before the flush: a load that sets it again meanwhile is covered by this flush or the next */
    if (PowerPCBase->pp_ICacheFlush68K)
    {
        PowerPCBase->pp_ICacheFlush68K = 0;
        return 1;
    }

    return 0;
}

ULONG KSystemCall(struct PrivatePPCBase *PowerPCBase, struct SysCall *sc)
{
    ULONG result = 0;

    switch (sc->sc_Function) {
        case SC_CREATEMSG:
        {
            return (ULONG)KCreateMsgFramePPC(PowerPCBase);
        }
        case SC_GETMSG:
        {
            return (ULONG)KGetMsgFramePPC(PowerPCBase);
        }
        case SC_FPUDISOWN:
        {
            KFPUDisown(PowerPCBase, (struct TaskPPC *)sc->sc_Arg[0]);
            break;
        }
        case SC_FREEMSG:
        {
            KFreeMsgFramePPC(PowerPCBase, (struct MsgFrame *)sc->sc_Arg[0]);
            break;
        }
        case SC_SENDMSG:
        {
            KSendMsgFramePPC(PowerPCBase, (struct MsgFrame *)sc->sc_Arg[0]);
            break;
        }
        case SC_SETCACHE:
        {
            /* from a handler, or a caller still using SystemCall */
            L_SetCache(PowerPCBase, sc->sc_Arg[0], (APTR)sc->sc_Arg[1], sc->sc_Arg[2]);
            break;
        }
        case SC_GETCPUSTATE:
        {
            /* no HID0, SDR1 or L2CR on Emu68; GetInfo does not read them */
            break;
        }
        default:
        {
            kprintf("[PPC] Unknown system call %d\n", sc->sc_Function);
            break;
        }
    }

    return result;
}

/*
    Never returns NULL: if all own frames are out, wait until the m68k
    sends some home on free_to_ppc (mf_create drains it). The m68k frees
    independently of this core, so spinning here with EE off makes
    progress -- as long as no own frame can only come back through
    post_to_ppc (a reply reusing our frame), which needs the external
    interrupt to be drained. Revisit if replies start reusing frames.
*/
struct MsgFrame *KCreateMsgFramePPC(struct PrivatePPCBase *PowerPCBase)
{
    struct MsgFrame *msgFrame;

    while ((msgFrame = mf_create(&PowerPCBase->pp_MFSelf)) == NULL)
        ;

    return msgFrame;
}

void KFreeMsgFramePPC(struct PrivatePPCBase* PowerPCBase, struct MsgFrame* msgFrame)
{
    mf_free(&PowerPCBase->pp_MFSelf, msgFrame);
}


struct MsgFrame* KGetMsgFramePPC(struct PrivatePPCBase* PowerPCBase)
{
    return mf_get(&PowerPCBase->pp_MFSelf);
}

void KSendMsgFramePPC(struct PrivatePPCBase* PowerPCBase, struct MsgFrame* msgFrame)
{
    mf_send(&PowerPCBase->pp_MFSelf, msgFrame);
    xring_kick_m68k();
}

/********************************************************************************************
*
*   An exception nobody claimed: report it to the m68k side and remove the task.
*
*********************************************************************************************/

void CommonExcError(struct PrivatePPCBase* PowerPCBase, struct iframe* iframe)
{
    ULONG id = iframe->if_Context.ec_ExcID;

    /* These lists are walked on every pass; nothing claiming them is no error */
    if ((id == EXCF_INTERRUPT) || (id == EXCF_DECREMENTER) || (id == EXCF_TRACE) || (id == EXCF_PERFMON))
    {
        return;
    }

    struct TaskPPC* crashTask = PowerPCBase->pp_ThisPPCProc;
    struct PPCCrashInfo* ci = PowerPCBase->pp_CrashInfo;

    /* the report copies the context, FPSCR included */
    if (PowerPCBase->pp_LazyFPU)
        KFlushFPU(PowerPCBase);

    /*
        One full report at a time. A crash before the m68k has printed the previous
        one is still reported, with the essentials carried in the frame below.
        The ring push in KSendMsgFramePPC releases the buffer contents.
    */
    if ((ci) && (!ci->ci_Busy))
    {
        ci->ci_Task     = (ULONG)crashTask;
        ci->ci_TaskName = (crashTask) ? (ULONG)crashTask->tp_Task.tc_Node.ln_Name : 0;
        ci->ci_ExcNum   = iframe->if_ExcNum;
        L_CopyMemPPC(PowerPCBase, &iframe->if_Context, &ci->ci_Context, sizeof(struct EXCContext));
        ci->ci_Busy     = 1;
    }

    struct MsgFrame* myFrame = KCreateMsgFramePPC(PowerPCBase);
    myFrame->mf_Identifier = ID_CRSH;
    myFrame->mf_Arg[0] = (ULONG)crashTask;
    myFrame->mf_Arg[1] = iframe->if_ExcNum;
    myFrame->mf_Arg[2] = iframe->if_Context.ec_UPC.ec_SRR0;
    KSendMsgFramePPC(PowerPCBase, myFrame);

    /*
        Tell the 68k mirror, if the task has one. For a task started by RunPPC it is
        the caller, waiting in WaitForPPC: RunPPC returns PPERR_MISCERR and the
        mirror is removed, so the next RunPPC starts a fresh PPC task. A mirror the
        master process created for a PPC-created task ends, as on ID_END.
    */
    struct MsgPort* mirrorPort = (crashTask) ? ((struct PrivateTask*)crashTask)->pt_MirrorPort : NULL;

    if (mirrorPort)
    {
        struct MsgFrame* failFrame = KCreateMsgFramePPC(PowerPCBase);
        failFrame->mf_Identifier = ID_FAIL;
        failFrame->mf_MirrorPort = mirrorPort;
        failFrame->mf_PPCTask    = crashTask;
        KSendMsgFramePPC(PowerPCBase, failFrame);
    }

    if (crashTask)          /* with no task there is nothing to tear down */
    {
        crashTask->tp_Task.tc_State = TS_REMOVED;
        crashTask->tp_Flags |= TASKPPCF_CRASHED;
        if (crashTask->tp_TaskPtr)
        {
            L_RemovePPC(PowerPCBase, (struct Node*)crashTask->tp_TaskPtr);
            crashTask->tp_TaskPtr = NULL;
            PowerPCBase->pp_NumAllTasks -= 1;
        }
    }

    SwitchPPC(PowerPCBase, iframe);
}
