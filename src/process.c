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

#include <exec/types.h>
#include <exec/tasks.h>
#include <exec/execbase.h>
#include <dos/dos.h>
#include <dos/dostags.h>
#include <dos/var.h>
#include <powerpc/powerpc.h>
#include <powerpc/tasksPPC.h>

#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/powerpc.h>
#include <proto/devicetree.h>

#include "powerpc.h"
#include "powerpc_private.h"
#include "libstructs.h"
#include "support.h"
#include "constants.h"
#include "xring.h"
#include "asmstubs.h"

struct StartupMessage {
    struct Message msg;
    struct PrivatePPCBase *PPCBase;
};

/********************************************************************************************
*
*	Process that handles messages from the PPC.
*
*********************************************************************************************/

void MirrorTask(void)
{
    struct ExecBase* SysBase = *(struct ExecBase **)4UL;
    struct Task* myTask = FindTask(NULL);
    struct StartupMessage *msg = (struct StartupMessage *)GetMsg(&((struct Process*)myTask)->pr_MsgPort);
    struct PrivatePPCBase * PowerPCBase = msg->PPCBase;

    struct MsgFrame* myFrame;
    struct MsgPort* mirrorPort;
    struct MirrorTask* myMirror = NULL;

    ReplyMsg((struct Message *)msg);

    BPTR startDir = ((struct Process*)myTask)->pr_CurrentDir;

    ULONG mySignal = Wait(SIGBREAKF_CTRL_F);

    myTask->tc_Flags &= ~TF_PPC;

    /*
        The list entry before the port. The interrupt delivers frames only to a port
        with an entry on pp_MirrorList (MirrorPortAlive), so a mirror without one would
        never receive anything, not even its ID_END. It ends here instead, as on a
        failed CreateMsgPort.
    */
    if (!(myMirror = (struct MirrorTask*)AllocVec(sizeof(struct MirrorTask),
                                                  (MEMF_PUBLIC | MEMF_CLEAR))))
    {
        ((struct Process*)myTask)->pr_CurrentDir = startDir;
        return;
    }

    if (!(mirrorPort = CreateMsgPort()))
    {
        FreeVec(myMirror);
        ((struct Process*)myTask)->pr_CurrentDir = startDir;
        return;
    }

    myTask->tc_Flags |= TF_PPC;

    if (myFrame = (struct MsgFrame*)myTask->tc_UserData)
    {
        PutMsg(mirrorPort, (struct Message*)myFrame);
    }

    myMirror->mt_Task    = myTask;
    myMirror->mt_Port    = mirrorPort;
    myMirror->mt_PPCTask = myFrame ? myFrame->mf_PPCTask : NULL;

    Disable();

    AddHead((struct List*)&PowerPCBase->pp_MirrorList,
            (struct Node*)myMirror);

    Enable();

    ULONG andTemp = ~(0xfff + (1 << (ULONG)mirrorPort->mp_SigBit));

    while (1)
    {
        mySignal = IsListEmpty((struct List*)&mirrorPort->mp_MsgList)
                    ? Wait((ULONG)myTask->tc_SigAlloc & 0xfffff000)
                    : (ULONG)(1 << (ULONG)mirrorPort->mp_SigBit);

        if (mySignal & (1 << (ULONG)mirrorPort->mp_SigBit))
        {
            myTask->tc_SigRecvd |= (mySignal & andTemp);
            while (myFrame = (struct MsgFrame*)GetMsg(mirrorPort))
            {
                if (myFrame->mf_Identifier == ID_T68K)
                {
                    myTask->tc_SigAlloc = myFrame->mf_Arg[0]
                                        | (1 << (ULONG)mirrorPort->mp_SigBit);
                    myTask->tc_SigRecvd |= myFrame->mf_Signals;
                    myFrame->mf_MirrorPort = mirrorPort;

                    myMirror->mt_Nest++;
                    Run68KCode(SysBase, &myFrame->mf_PPCArgs);
                    myMirror->mt_Nest--;

                    /* the PPC task crashed in a RunPPC made from this call: it ends this
                     * mirror, as ID_FAIL does (WaitForPPC marked the entry and left it to us) */
                    if (myMirror->mt_Failed)
                    {
                        FreeMsgFrame(PowerPCBase, myFrame);
                        Disable();
                        Remove((struct Node*)myMirror);
                        Enable();
                        FreeVec(myMirror);
                        ((struct Process*)myTask)->pr_CurrentDir = startDir;
                        return;
                    }

                    /* not cleared: the copy below overwrites all 192 bytes (G1 D) */
                    struct MsgFrame* doneFrame = CreateMsgFrameNoClear(PowerPCBase);

                    CopyMemQuick((APTR)myFrame, (APTR)doneFrame, sizeof(struct MsgFrame));

                    doneFrame->mf_Identifier = ID_DONE;

                    /* atomic fetch-and-clear -- FIXES.md item 20, the same race
                    * as functions68k.c's ID_T68K handler, which carries the
                    * reasoning. A signal arriving between the capture and the
                    * clear was discarded by the xor. */
                    doneFrame->mf_Signals    = SetSignal(0L, andTemp) & andTemp;
                    doneFrame->mf_Arg[0]     = (ULONG)myTask;
                    doneFrame->mf_Arg[1]     = myTask->tc_SigAlloc;

                    SendMsgFrame(PowerPCBase, doneFrame);
                    FreeMsgFrame(PowerPCBase, myFrame);
                }
                else if ((myFrame->mf_Identifier == ID_END) || (myFrame->mf_Identifier == ID_FAIL))
                {
                    /* ID_FAIL: the PPC task crashed, its mirror ends the same way */
                    FreeMsgFrame(PowerPCBase, myFrame);

                    /* take the entry registered above back out, so the list
                    * holds only live mirrors. The port is left alone: this
                    * function never deleted it, and changing that is a separate
                    * question from registering the pairing. */
                    if (myMirror)
                    {
                        Disable();
                        Remove((struct Node*)myMirror);
                        Enable();
                        FreeVec(myMirror);
                    }
                    ((struct Process*)myTask)->pr_CurrentDir = startDir;
                    return;
                }
                else
                {
                    FreeMsgFrame(PowerPCBase, myFrame);
                }
            }
        }
        else if (mySignal & andTemp)
        {
            struct MsgFrame* crossFrame = CreateMsgFrame(PowerPCBase);
            crossFrame->mf_Identifier   = ID_LLPP;
            crossFrame->mf_Signals      = (mySignal & andTemp);
            crossFrame->mf_Arg[0]       = (ULONG)myTask;
            SendMsgFrame(PowerPCBase, crossFrame);
        }
    }
}

/*
    LoadSeg/NewLoadSeg patches

    Code the 68k loads may be run by the PPC next, at an address where the PPC JIT
    still holds translations of older code. After a successful load the PPC is asked
    to flush its instruction cache: the flag is read at the next exception exit
    (Exception_Entry), and an empty kick makes that exception happen now, also when
    a PPC task is running. Any RunPPC or Run68K reply that starts the new code comes
    later through the same kick path, so it always finds the cache flushed.

    Every load flushes, 68k-only programs too: on Emu68 a flush only bumps the JIT
    epoch, and loads are rare compared to the cost of telling the kinds apart.
*/
static void RequestPPCICacheFlush(struct PrivatePPCBase *PowerPCBase)
{
    struct ExecBase *SysBase = PowerPCBase->pp_Public.PPC_SysLib;

    PowerPCBase->pp_ICacheFlush68K = 1;
    Supervisor((APTR)xring_kick_ppc);       /* nop + flag store: the flag is visible first */
}

BPTR L_LoadSeg(REGARG(STRPTR name, "d1"), REGARG(struct Library *DOSBase, "a6"))
{
    struct PrivatePPCBase* PowerPCBase = *(struct PrivatePPCBase**)GLOBAL_PPCBASE;

    BPTR (*LoadSeg_ptr)(REGARG(STRPTR, "d1"), REGARG(struct Library *, "a6")) = PowerPCBase->pp_OldLoadSeg;

    BPTR seglist = LoadSeg_ptr(name, DOSBase);

    if (seglist)
        RequestPPCICacheFlush(PowerPCBase);

    return seglist;
}

BPTR L_NewLoadSeg(REGARG(STRPTR file, "d1"), REGARG(struct TagItem *tags, "d2"), REGARG(struct Library *DOSBase, "a6"))
{
    struct PrivatePPCBase* PowerPCBase = *(struct PrivatePPCBase**)GLOBAL_PPCBASE;

    BPTR (*NewLoadSeg_ptr)(REGARG(STRPTR, "d1"), REGARG(struct TagItem *, "d2"), REGARG(struct Library *, "a6")) = PowerPCBase->pp_OldNewLoadSeg;

    BPTR seglist = NewLoadSeg_ptr(file, tags, DOSBase);

    if (seglist)
        RequestPPCICacheFlush(PowerPCBase);

    return seglist;
}

void L_RemTask(REGARG(struct Task *task, "a1"), REGARG(struct ExecBase *SysBase, "a6"))
{
    struct PrivatePPCBase* PowerPCBase = *(struct PrivatePPCBase**)GLOBAL_PPCBASE;

    APTR (*RemTask_ptr)(REGARG(struct Task *, "a1"), REGARG(struct ExecBase *, "a6")) = PowerPCBase->pp_OldRemTask;

    /* RemTask(NULL) removes the caller; the helper list stores real pointers */
    struct Task *victim = task ? task : SysBase->ThisTask;
    struct ExitHelperNode *ehn;

    commonRemTask(task, 0, SysBase);

    /*
        The task leaves for good now: its exit helper (if any) is either behind
        it already or will never run, so it can go to the trashcan for reuse.
    */
    Forbid();
    for (ehn = (struct ExitHelperNode *)PowerPCBase->pp_HelperCodeRunning.mlh_Head;
         ehn->ehn_Node.mln_Succ != NULL;
         ehn = (struct ExitHelperNode *)ehn->ehn_Node.mln_Succ)
    {
        if (ehn->ehn_Task == victim)
        {
            Remove((struct Node *)&ehn->ehn_Node);
            AddTail((struct List *)&PowerPCBase->pp_HelperCodeTrashcan, (struct Node *)&ehn->ehn_Node);
            break;
        }
    }
    Permit();

    RemTask_ptr(task, SysBase);     /* the original argument, NULL stays NULL */
}

/* This is the task finalizer which attempts to destroy mirror task if such exists */
void commonRemTaskTrampoline(REGARG(struct ExitHelperNode *ehn, "a0"))
{
    struct ExecBase *SysBase = *(struct ExecBase **)4UL;

    (void)ehn;      /* registered in L_AddTask, retired in L_RemTask */

    commonRemTask(NULL, 0, SysBase);
}

void finalizer()
{
    struct ExecBase *SysBase = *(struct ExecBase **)4UL;
    struct Task *task = FindTask(NULL);

    L_RemTask(task, SysBase);
}

APTR L_AddTask(REGARG(struct Task *task, "a1"), REGARG(APTR initialPC, "a2"), REGARG(APTR finalPC, "a3"), REGARG(struct ExecBase *SysBase, "a6"))
{
    struct PrivatePPCBase* PowerPCBase = *(struct PrivatePPCBase**)GLOBAL_PPCBASE;

    APTR (*AddTask_ptr)(REGARG(struct Task *, "a1"), REGARG(APTR, "a2"), REGARG(APTR, "a3"), REGARG(struct ExecBase *, "a6")) = PowerPCBase->pp_OldAddTask;

    /* Tasks cannot have PPC mirrors */
    if (task->tc_Node.ln_Type == NT_PROCESS)
    {
        /* No finalPC defined? Use L_RemTask directly */
        if (!(finalPC))
        {
            finalPC = (APTR)&finalizer;
        }
        else
        {
            /* Create trampoline code. */
            Forbid();
            struct ExitHelperNode *ehn = (struct ExitHelperNode *)RemHead(&PowerPCBase->pp_HelperCodeTrashcan);
            Permit();

            /* Trashcan had no trampoline to use, allocate it now */
            if (ehn == NULL) {
                ehn = AllocVec(sizeof(struct ExitHelperNode), MEMF_PUBLIC);
            }

            if (ehn != NULL)
            {
                ULONG i = 0;

                // movem.l d0-a6,-(a7)
                ehn->ehn_Code[i++] = 0x48e7;
                ehn->ehn_Code[i++] = 0xfffe;

                // lea ehn, a0
                ehn->ehn_Code[i++] = 0x41f9;
                ehn->ehn_Code[i++] = ((ULONG)ehn) >> 16;
                ehn->ehn_Code[i++] = ((ULONG)ehn) & 0xffff;

                // jsr commonRemTaskTrampoline
                ehn->ehn_Code[i++] = 0x4eb9;
                ehn->ehn_Code[i++] = ((ULONG)commonRemTaskTrampoline) >> 16;
                ehn->ehn_Code[i++] = ((ULONG)commonRemTaskTrampoline) & 0xffff;

                // movem.l (a7)+,d0-a6
                ehn->ehn_Code[i++] = 0x4cdf;
                ehn->ehn_Code[i++] = 0x7fff;

                // jmp finalPC
                ehn->ehn_Code[i++] = 0x4ef9;
                ehn->ehn_Code[i++] = ((ULONG)finalPC) >> 16;
                ehn->ehn_Code[i++] = ((ULONG)finalPC) & 0xffff;

                // We have generated code - clear instruction cache now!
                CacheClearE(0, 0xffffffff, CACRF_ClearI);

                /*
                    Registered before the task exists: a new task may run, and
                    even end, before AddTask returns, and a process removed from
                    outside (RemTask(other)) never runs its finalPC but must
                    still return the helper.
                */
                ehn->ehn_Task = task;
                Forbid();
                AddHead((struct List *)&PowerPCBase->pp_HelperCodeRunning, (struct Node *)&ehn->ehn_Node);
                Permit();

                finalPC = (APTR)&ehn->ehn_Code[0];

                APTR result = AddTask_ptr(task, initialPC, finalPC, SysBase);

                if (result == NULL)
                {
                    /* AddTask failed: the task never runs, the helper is free again */
                    Forbid();
                    Remove((struct Node *)&ehn->ehn_Node);
                    AddHead((struct List *)&PowerPCBase->pp_HelperCodeTrashcan, (struct Node *)&ehn->ehn_Node);
                    Permit();
                }

                return result;
            }
        }
    }

    return AddTask_ptr(task, initialPC, finalPC, SysBase);
}

static const char CrashMessage[] =
    "Task name: '%s'  Task address: %08lx\n"
    "Exception: %s\n\n"
    "SRR0: %08lx    SRR1:  %08lx    DAR:   %08lx    DSISR: %08lx\n"
    "CR:   %08lx    XER:   %08lx    LR:    %08lx    CTR:   %08lx\n"
    "FPSCR: %08lx\n\n"
    "R0-R3:   %08lx %08lx %08lx %08lx\n"
    "R4-R7:   %08lx %08lx %08lx %08lx\n"
    "R8-R11:  %08lx %08lx %08lx %08lx\n"
    "R12-R15: %08lx %08lx %08lx %08lx\n"
    "R16-R19: %08lx %08lx %08lx %08lx\n"
    "R20-R23: %08lx %08lx %08lx %08lx\n"
    "R24-R27: %08lx %08lx %08lx %08lx\n"
    "R28-R31: %08lx %08lx %08lx %08lx\n\n"
    "Opcodes: %08lx %08lx %08lx %08lx %08lx\n\n";

static const char CrashShort[] = "PPC task %08lx: %s exception at %08lx\n";

static const char *ExceptionName(ULONG excNum)
{
    switch (excNum)
    {
        case 0x01: return "System Reset";
        case 0x02: return "Machine Check";
        case 0x03: return "Data Storage";
        case 0x04: return "Instruction Storage";
        case 0x05: return "External Interrupt";
        case 0x06: return "Alignment";
        case 0x07: return "Program";
        case 0x08: return "FP Unavailable";
        case 0x09: return "Decrementer";
        case 0x0c: return "System Call";
        case 0x0d: return "Trace";
        case 0x0e: return "FP Assist";
        case 0x0f: return "Performance Monitor";
        default:   return "Unknown";
    }
}

struct TaskPPC* L_CreatePPCTask(REGARG(struct TagItem* TagItems, "a0"), REGARG(struct PrivatePPCBase* PowerPCBase, "a6"));

/*
    Starts Kryten, the PPC cleanup task (SystemStart). It runs in a process of its
    own because CreatePPCTask goes through RunPPC and the PPC side allocates with
    68k round trips that the master process serves -- the master process cannot
    wait in RunPPC itself. When this process ends, its RunPPC mirror ends with it
    (RemTask patch), and Kryten frees that PPC task like any other.
*/
static void KrytenStarter(void)
{
    struct ExecBase *SysBase = *(struct ExecBase **)4UL;
    struct PrivatePPCBase *PowerPCBase = *(struct PrivatePPCBase **)GLOBAL_PPCBASE;

    (void)SysBase;

    struct TagItem tags[] = {
        { TASKATTR_CODE,   *(ULONG *)((ULONG)PowerPCBase + _LVOSystemStart + 2) },
        { TASKATTR_NAME,   (ULONG)"Kryten" },
        { TASKATTR_R3,     (ULONG)PowerPCBase },
        { TASKATTR_SYSTEM, TRUE },
        { TAG_DONE,        0UL }
    };

    if (!L_CreatePPCTask(tags, PowerPCBase))
    {
        bug("[PPC.m68k] Error setting up Kryten PPC process\n");
    }
}

void powerpc_proc()
{
    struct ExecBase *SysBase = *(struct ExecBase **)4UL;
    struct Library *DOSBase = OpenLibrary("dos.library", 0);
    struct Process *self = (struct Process *)FindTask(NULL);
    struct MFShared *shared;
    struct XBoot *boot;
    struct MsgPort *masterPort = CreateMsgPort();

    bug("[PPC.m68k] powerpc.library process\n");

    WaitPort(&self->pr_MsgPort);

    /* Get startupt message with PPCBase */
    struct StartupMessage *msg = (struct StartupMessage *)GetMsg(&self->pr_MsgPort);
    struct PrivatePPCBase * PowerPCBase = msg->PPCBase;

    ReplyMsg((struct Message *)msg);

    PowerPCBase->pp_MasterControl = masterPort;
    PowerPCBase->pp_iFrame = AllocMem(sizeof(struct iframe), MEMF_PUBLIC);

    bug("[PPC.m68k] Exception frame at %08lx\n", (ULONG)PowerPCBase->pp_iFrame);

    /*
        Prepare storage for MsgFrame pool and rings, 64-byte aligned
    */
    shared = AllocMem(sizeof(struct MFShared) + 64, MEMF_PUBLIC | MEMF_CLEAR);
    shared = (struct MFShared *)(((ULONG)shared + 63) & ~63);
    
    bug("[PPC.m68k] Message rings at %08lx\n", (ULONG)shared);

    mf_shared_init(shared);

    boot = AllocVec(sizeof(struct XBoot), MEMF_PUBLIC | MEMF_CLEAR);
    boot->magic = XBOOT_MAGIC;
    boot->git_hash = GIT_HASH;
    boot->ppcbase = (uint32_t)PowerPCBase;
    boot->shared = (uint32_t)shared;
    boot->status = XBOOT_PENDING;
    
    boot->ppc_pool = (uint32_t)AllocVec(MF_POOL_FRAMES * sizeof(struct MsgFrame), MEMF_PUBLIC | MEMF_CLEAR);
    boot->ppc_frames = MF_POOL_FRAMES;

#if HAVE_MMU
    /* PPC MMU switches, set by the ppc overlay of Emu68 (see src/config.h) */
    {
        APTR DeviceTreeBase = OpenResource("devicetree.resource");
        APTR diag = DeviceTreeBase ? DT_OpenKey("/emu68/diag") : NULL;

        if (diag)
        {
            if (DT_FindProperty(diag, "powerpc-mmu-test"))
                boot->mmu_flags = XBOOT_MMU_ON | XBOOT_MMU_TEST;
            else if (DT_FindProperty(diag, "powerpc-mmu"))
                boot->mmu_flags = XBOOT_MMU_ON;
        }
    }

    /*
        Page table for the PPC MMU. It has to be aligned to its size, exec has no aligned
        allocation: up to 64 KB are wasted. Never freed, the PPC uses it until reset.
    */
    if (boot->mmu_flags & XBOOT_MMU_ON)
    {
        ULONG mem = (ULONG)AllocVec(2 * MMU_HTAB_SIZE + MMU_TEST_PAGES * 4096, MEMF_PUBLIC | MEMF_CLEAR);

        if (mem)
        {
            boot->mmu_htab = (mem + MMU_HTAB_SIZE - 1) & ~(MMU_HTAB_SIZE - 1);
            boot->mmu_test = boot->mmu_htab + MMU_HTAB_SIZE;
        }
        bug("[PPC.m68k] MMU on (flags %ld), page table at %08lx\n", boot->mmu_flags, boot->mmu_htab);
    }
#endif

    bug("[PPC.m68k] Boot message for PPC kernel at %08lx\n", (ULONG)boot);

    mf_side_init(&PowerPCBase->pp_MFSelf, shared, (struct MsgFrame *)AllocVec(MF_POOL_FRAMES * sizeof(struct MsgFrame), MEMF_PUBLIC | MEMF_CLEAR), MF_POOL_FRAMES);

    /* Trashcan for helper code */
    NewMinList(&PowerPCBase->pp_HelperCodeTrashcan);
    NewMinList(&PowerPCBase->pp_HelperCodeRunning);

    /* Put PowerPCBase at high memory location - this is not clean */
    *(struct PrivatePPCBase **)GLOBAL_PPCBASE = PowerPCBase;

    /* Patch exec's functions; dos.library's LoadSeg patches follow once the PPC is up */
    PowerPCBase->pp_OldAddTask    = SetFunction((struct Library*)SysBase, _LVOAddTask,    (ULONG (*)())L_AddTask);
    PowerPCBase->pp_OldRemTask    = SetFunction((struct Library*)SysBase, _LVORemTask,    (ULONG (*)())L_RemTask);

    /*
        Initialize PowerPC side now, based on the information we know:
        - PPC ROM is at its high prefix address 0xfff00000
        - PPC has started on boot from RESET vector at 0xfff00100
        - PPC is spinning on 0xffefff80, waiting for PPCBase at that address
        - Once PPC receives library base there, it starts its initialization,
            patches the library functions at PPCBase and calls back sending a 
            XMessage signalling the pp_WaitingTask with pp_WaitingTaskBit signal
    */

    /* Crash report buffer, filled by the PPC kernel in CommonExcError */
    PowerPCBase->pp_CrashInfo = AllocVec(sizeof(struct PPCCrashInfo), MEMF_PUBLIC | MEMF_CLEAR);

    /* WarpOS 5 software looks for warp.library; the dummy needs no running PPC */
    InitWarpLibrary(PowerPCBase);

    /*
        THE PPC IS STARTED ON THE FIRST OPENLIBRARY OF powerpc.library (L_Open, init.c).
        This process runs as soon as dos.library can be opened, long before the
        startup-sequence has assigned ENV:, and the settings read below must be fixed
        before the PPC kernel runs. Until then nothing talks to the PPC: the AddTask and
        RemTask patches only reach it for tasks with a mirror, and mirrors appear only
        once a PPC task exists.

        The port was set up in init.c with PA_IGNORE, so openers that came before this
        point are queued; WaitPort returns at once for them.
    */
    {
        BYTE sigBit = AllocSignal(-1);

        Forbid();
        PowerPCBase->pp_InitPort.mp_SigBit = sigBit;
        PowerPCBase->pp_InitPort.mp_SigTask = &self->pr_Task;
        PowerPCBase->pp_InitPort.mp_Flags = PA_SIGNAL;
        Permit();

        bug("[PPC.m68k] Waiting for the first OpenLibrary of powerpc.library\n");

        WaitPort(&PowerPCBase->pp_InitPort);
    }

    /*
        Settings, read once: changing them needs a reboot. A missing ENV: (an open
        before the startup-sequence assigned it) gives the defaults; the process
        has pr_WindowPtr = -1, so no requester appears.
    */
    {
        char value[8];

        if (GetVar((CONST_STRPTR)"powerpc/LazyFPU", (STRPTR)value, sizeof(value), GVF_GLOBAL_ONLY) > 0)
        {
            if (value[0] == '1' || value[0] == 'y' || value[0] == 'Y')
                PowerPCBase->pp_LazyFPU = 1;
        }

        bug("[PPC.m68k] LazyFPU: %s\n", (ULONG)(PowerPCBase->pp_LazyFPU ? "on" : "off"));
    }

    bug("[PPC.m68k] Ringing on doorbell to wake up PPC...\n");

    asm volatile("nop; move.l %0,%1"::"r"(boot),"m"(*(volatile uint32_t *)STARTUP_DOORBELL):"memory","cc");

    /*
        Wait for a signal from interrupt
    */
    bug("[PPC.m68k] Waiting for signal from interrupt\n");

    Wait(SIGF_SINGLE);

    bug("[PPC.m68k] Interrupt received\n");

    /*
        Patch dos.library's loaders only now: they kick the PPC, which must not take
        an external interrupt before its kernel has set up the rings.
    */
    Forbid();
    PowerPCBase->pp_OldLoadSeg    = SetFunction((struct Library*)DOSBase, _LVOLoadSeg,    (ULONG (*)())L_LoadSeg);
    PowerPCBase->pp_OldNewLoadSeg = SetFunction((struct Library*)DOSBase, _LVONewLoadSeg, (ULONG (*)())L_NewLoadSeg);
    Permit();

    {
        static const char *name = "Kryten starter";
        const struct TagItem krytenTags[] = {
            { NP_Entry,     (ULONG)KrytenStarter },
            { NP_Name,      (ULONG)name },
            { NP_WindowPtr, -1 },
            { NP_StackSize, 0x4000 },
            { TAG_DONE,     0UL },
        };

        CreateNewProc(krytenTags);
    }

    /*
        The PPC is up: let the waiting openers go. Flag and replies in one Forbid
        section, so an L_Open either sees the flag or has its message replied here.
    */
    {
        struct Message *opener;

        Forbid();
        PowerPCBase->pp_PPCReady = 1;
        while ((opener = GetMsg(&PowerPCBase->pp_InitPort)) != NULL)
            ReplyMsg(opener);
        PowerPCBase->pp_InitPort.mp_Flags = PA_IGNORE;
        PowerPCBase->pp_InitPort.mp_SigTask = NULL;
        Permit();

        FreeSignal(PowerPCBase->pp_InitPort.mp_SigBit);
    }

    bug("[PPC.m68k] Entering main loop\n");

    while(1)
    {
        WaitPort(masterPort);
        struct MsgFrame *msgFrame;

        while ((msgFrame = (struct MsgFrame*)GetMsg(masterPort)) != NULL)
        {
            self->pr_Task.tc_Flags |= TF_PPC;

            if (msgFrame->mf_Message.mn_Node.ln_Type == NT_REPLYMSG)
            {
                if(msgFrame->mf_Message.mn_Node.ln_Name)
                {
                    struct MsgFrame* newFrame = CreateMsgFrame(PowerPCBase);
                    newFrame->mf_Identifier = ID_XMSG;
                    newFrame->mf_Arg[0] = (ULONG)msgFrame;
                    newFrame->mf_Message.mn_ReplyPort = (struct MsgPort*)msgFrame->mf_Message.mn_Node.ln_Name;
                    msgFrame->mf_Message.mn_ReplyPort = (struct MsgPort*)msgFrame->mf_Message.mn_Node.ln_Name;
                    SendMsgFrame(PowerPCBase, newFrame);
                }
                else
                {
                    bug("[PPC.m68k] MasterControl received illegal reply message\n");
                }
            }
            else
            {
                switch (msgFrame->mf_Identifier)
                {
                    case ID_T68K:
                    {
                        char *ppcName = msgFrame->mf_PPCTask->tp_Task.tc_Node.ln_Name;
                        char nameAppend[] = "_68K\0";
                        ULONG nameLen = 0;
                        char *Name68k;
                        struct Process* myProc;

                        while (ppcName[nameLen])
                        {
                            nameLen++;
                        }

                        self->pr_Task.tc_Flags &= ~TF_PPC;

                        while (!(Name68k = AllocVec(nameLen + 5, MEMF_PUBLIC)))
                        {
                            Delay(50);
                        }

                        CopyMem(ppcName, Name68k, nameLen);
                        CopyMem(&nameAppend, &Name68k[nameLen], 5);

                        struct TagItem tags[] = {
                            NP_Entry, (ULONG)&MirrorTask,
                            NP_Name, (ULONG)Name68k,
                            NP_Priority, 0,
                            NP_StackSize, 0x20000,
                            TAG_DONE, 0UL
                        };

                        while (!(myProc = CreateNewProcTagList(tags)))
                        {
                            Delay(50);
                        }

                        struct StartupMessage message;
                        message.PPCBase = PowerPCBase;
                        message.msg.mn_Length = sizeof(struct StartupMessage);
                        message.msg.mn_ReplyPort = CreateMsgPort();
                        message.msg.mn_Node.ln_Type = NT_MESSAGE;

                        PutMsg(&myProc->pr_MsgPort, (struct Message *)&message);
                        WaitPort(message.msg.mn_ReplyPort);
                        GetMsg(message.msg.mn_ReplyPort);
                        DeleteMsgPort(message.msg.mn_ReplyPort);

                        FreeVec(Name68k);
                        self->pr_Task.tc_Flags |= TF_PPC;

                        myProc->pr_Task.tc_UserData = (APTR)msgFrame;
                        
                        myProc->pr_Task.tc_SigAlloc |= msgFrame->mf_Arg[0];
                        Signal((struct Task*)myProc, SIGBREAKF_CTRL_F);
                        break;
                    }
                    case ID_LL68:
                    {
                        ULONG (*DoLL68K_ptr)(REGARG(ULONG, "d0"), REGARG(ULONG, "d1"), REGARG(ULONG, "a0"),
                                REGARG(ULONG, "a1"), REGARG(ULONG, "a6")) =
                                (APTR)(msgFrame->mf_PPCArgs.PP_Regs[0] + msgFrame->mf_PPCArgs.PP_Regs[1]);
                        ULONG result = (*DoLL68K_ptr)(msgFrame->mf_PPCArgs.PP_Regs[4], msgFrame->mf_PPCArgs.PP_Regs[5],
                                msgFrame->mf_PPCArgs.PP_Regs[2], msgFrame->mf_PPCArgs.PP_Regs[3],
                                msgFrame->mf_PPCArgs.PP_Regs[0]);
                        struct MsgFrame* newFrame = CreateMsgFrame(PowerPCBase);
                        newFrame->mf_PPCArgs.PP_Regs[0] = result;
                        newFrame->mf_Identifier = ID_DNLL;
                        newFrame->mf_PPCTask = msgFrame->mf_PPCTask;

                        SendMsgFrame(PowerPCBase, newFrame);
                        FreeMsgFrame(PowerPCBase, msgFrame);

                        break;
                    }
                    case ID_DBGS:
                    {
                        #if 0
                        struct DebugArgs* dbargs = (struct DebugArgs*)&myFrame->mf_PPCArgs;
                        ULONG numargs = dbargs->db_Function >> 8;
                        dbargs->db_Function = FuncStrings[(dbargs->db_Function & 0xff)];
                        switch (numargs)
                        {
                            case 1:
                            {
                                mySPrintF68K((struct PPCBase*)PowerPCBase, "%s -> %s(%08lx)\n\0", (APTR)dbargs);
                                break;
                            }
                            case 2:
                            {
                                mySPrintF68K((struct PPCBase*)PowerPCBase, "%s -> %s(%08lx, %08lx)\n\0", (APTR)dbargs);
                                break;
                            }
                            case 3:
                            {
                                mySPrintF68K((struct PPCBase*)PowerPCBase, "%s -> %s(%08lx, %08lx, %08lx)\n\0", (APTR)dbargs);
                                break;
                            }
                            case 4:
                            {
                                mySPrintF68K((struct PPCBase*)PowerPCBase, "%s -> %s(%08lx, %08lx, %08lx, %08lx)\n\0", (APTR)dbargs);
                                break;
                            }
                            default:
                            {
                                mySPrintF68K((struct PPCBase*)PowerPCBase, "%s -> %s()\n\0", (APTR)dbargs);
                                break;
                            }

                        }
                        #endif
                        FreeMsgFrame(PowerPCBase, msgFrame);
                        break;
                    }
                    case ID_DBGE:
                    {
                        #if 0
                        struct DebugArgs* dbargs = (struct DebugArgs*)&myFrame->mf_PPCArgs;
                        dbargs->db_Function = FuncStrings[(dbargs->db_Function & 0xff)];
                        mySPrintF68K((struct PPCBase*)PowerPCBase, "%s -> %s() = %08lx\n\0", (APTR)dbargs);
                        #endif
                        FreeMsgFrame(PowerPCBase, msgFrame);
                        break;
                    }
                    case ID_CRSH:
                    {
                        struct PPCCrashInfo *ci = PowerPCBase->pp_CrashInfo;
                        ULONG task   = msgFrame->mf_Arg[0];
                        ULONG excNum = msgFrame->mf_Arg[1];
                        ULONG srr0   = msgFrame->mf_Arg[2];

                        FreeMsgFrame(PowerPCBase, msgFrame);

                        BPTR win = Open((CONST_STRPTR)"CON:0/20/680/300/PowerPC Exception/AUTO/CLOSE/WAIT/INACTIVE", MODE_NEWFILE);

                        if ((ci) && (ci->ci_Busy) && (ci->ci_Task == task))
                        {
                            struct EXCContext *ec = &ci->ci_Context;
                            ULONG args[13 + 32 + 5];
                            ULONG i = 0;

                            args[i++] = ci->ci_TaskName ? ci->ci_TaskName : (ULONG)"(none)";
                            args[i++] = task;
                            args[i++] = (ULONG)ExceptionName(ci->ci_ExcNum);
                            args[i++] = ec->ec_UPC.ec_SRR0;
                            args[i++] = ec->ec_SRR1;
                            args[i++] = ec->ec_DAR;
                            args[i++] = ec->ec_DSISR;
                            args[i++] = ec->ec_CR;
                            args[i++] = ec->ec_XER;
                            args[i++] = ec->ec_LR;
                            args[i++] = ec->ec_CTR;
                            args[i++] = ec->ec_FPSCR;
                            for (ULONG r = 0; r < 32; r++)
                                args[i++] = ec->ec_GPR[r];

                            ULONG *code = (ULONG*)ec->ec_UPC.ec_SRR0;
                            args[i++] = code[-2];
                            args[i++] = code[-1];
                            args[i++] = code[0];
                            args[i++] = code[1];
                            args[i++] = code[2];

                            if (win) VFPrintf(win, (CONST_STRPTR)CrashMessage, (APTR)args);
                            kprintf(CrashMessage, args);

                            __asm__ __volatile__("nop" ::: "memory");   /* reads done before the buffer is handed back */
                            ci->ci_Busy = 0;
                        }
                        else
                        {
                            /* Crash while the previous report was still being printed: the essentials only */
                            ULONG args[] = { task, (ULONG)ExceptionName(excNum), srr0 };
                            if (win) VFPrintf(win, (CONST_STRPTR)CrashShort, (APTR)args);
                            kprintf(CrashShort, args);
                        }

                        if (win) Close(win);
                        break;
                    }
                    default:
                    {
                        #if 0
                        PrintError(SysBase, "68K received an illegal command packet");
                        D(("68K received an illegal command packet\n"));
                        #endif
                        break;
                    }
                }
            }
        }
    }
}

void starter_task(struct PrivatePPCBase * PPCBase)
{
    struct ExecBase *SysBase = PPCBase->pp_Public.PPC_SysLib;
    struct Library *DOSBase;
    struct MsgPort *msgPort = CreateMsgPort();
    struct timerequest *tr = CreateIORequest(msgPort, sizeof(struct timerequest));

    OpenDevice("timer.device", UNIT_VBLANK, (struct IORequest *)tr, 0);

    bug("[PPC.m68k] Waiting for dos.library\n");

    while(!(DOSBase = OpenLibrary("dos.library", 0)))
    {
        tr->tr_time.tv_usec = 0;
        tr->tr_time.tv_sec = 1;
        tr->tr_node.io_Command = TR_ADDREQUEST;

        DoIO((struct IORequest *)tr);
    };

    bug("[PPC.m68k] dos.library opened at %08lx\n", (ULONG)DOSBase);

    /* Update fields in PowerPCBase, otherwise some software may crash */
    PPCBase->pp_Public.PPC_DosLib = DOSBase;
    PPCBase->pp_Public.PPC_DosVer = (UBYTE)DOSBase->lib_Version;

    const struct TagItem tags[] = {
        { NP_Entry,     (ULONG)powerpc_proc },
        { NP_Priority,  5 },
        { NP_Name,      (ULONG)PPCBase->pp_Public.PPC_LibNode.lib_Node.ln_Name },
        { NP_WindowPtr, -1 },
        { NP_StackSize,  0x20000 },
        { TAG_DONE,     0UL },
    };

    struct StartupMessage message;
    message.PPCBase = PPCBase;
    message.msg.mn_Length = sizeof(struct StartupMessage);
    message.msg.mn_ReplyPort = CreateMsgPort();
    message.msg.mn_Node.ln_Type = NT_MESSAGE;

    PPCBase->pp_MasterProcess = CreateNewProc(tags);
    PutMsg(&PPCBase->pp_MasterProcess->pr_MsgPort, (struct Message *)&message);
    WaitPort(message.msg.mn_ReplyPort);
    DeleteMsgPort(message.msg.mn_ReplyPort);

    CloseLibrary(DOSBase);
    CloseDevice((struct IORequest *)tr);
    DeleteIORequest(tr);
    DeleteMsgPort(msgPort);

    bug("[PPC.m68k] powerpc.library process initialized, starter task may die now\n");
}

void start_powerpc_proc(struct PrivatePPCBase * PPCBase)
{
    bug("[PPC.m68k] Starting powerpc.library process from task\n");

    NewCreateTask(
        TASKTAG_PC,    (ULONG)starter_task ,
        TASKTAG_NAME,  (ULONG)"powerpc.library delayed startup" ,
        TASKTAG_PRI,   50 ,
        TASKTAG_STACKSIZE, 8192 ,
        TASKTAG_ARG1, (ULONG)PPCBase ,
        TAG_DONE,      0
    );
}
