/*
    Copyright © 2027 Michal Schulz <michal.schulz@gmx.de>
    https://github.com/michalsc

    This Source Code Form is subject to the terms of the
    Mozilla Public License, v. 2.0. If a copy of the MPL was not distributed
    with this file, You can obtain one at http://mozilla.org/MPL/2.0/.
*/

/*
    PowerPC 750 MMU setup (HAVE_MMU, src/config.h). Switched on at boot by /emu68/diag
    properties powerpc-mmu and powerpc-mmu-test (Emu68 overlay ppc.dts).

    Memory map, everything one to one:
    - DBAT0-6 and IBAT0-6: 0x00000000 - 0x6fffffff in 256 MB blocks, read/write for
      user and supervisor. Chip RAM, the chipset, fast RAM and the P96 framebuffer.
    - Page table: the boot stack below 0xfff00000 (read/write) and the PPC ROM at
      0xfff00000 (read only), entered at boot and never evicted.
    - Everything else is mapped one to one on its first access (MMUDataFault, MMUInstFault).
    - DBAT7 and segment 10 are kept free for the boot tests.

    The page table (64 KB, HTABMASK 0) comes from the 68k side (src/process.c). It has to
    lie below 0x70000000: the PPC writes it through BAT translation, a page fault on the
    table itself could never be resolved. Without a table DBAT7/IBAT7 map the top 256 MB
    instead and nothing is paged.

    Segment register n holds VSID n, Ks = 0 and Kp = 1: supervisor has key 0, user key 1.
    The same pages are read/write for both with PP = 2.

    No .data in the ROM: all state is in PowerPCBase (pp_MMU*).
*/

#include <exec/types.h>
#include <powerpc/powerpc.h>
#include "../src/powerpc.h"
#include "../src/libstructs.h"
#include "../src/msgframe.h"
#include "../src/constants.h"
#include "support.h"
#include "mmu.h"

#if HAVE_MMU

#define SEG_KS          0x40000000
#define SEG_KP          0x20000000

/* PTE_VALID, PTE_HASHID, PTE_REFERENCED, PTE_CHANGED and BAT_* from src/constants.h */
#define PTE_M           0x00000010      /* WIMG in word 1 of a PTE and in BATL: memory coherence */
#define PP_NONE         0               /* with key 1; read/write with key 0 */
#define PP_RO_KEY1      1               /* read only with key 1; read/write with key 0 */
#define PP_RW           2
#define PP_RO           3

#define DSISR_NOT_FOUND 0x40000000
#define DSISR_PROTECT   0x08000000
#define DSISR_STORE     0x02000000

#define SRR1_NOT_FOUND  0x40000000      /* ISI causes in SRR1 */
#define SRR1_NO_EXECUTE 0x10000000
#define SRR1_PROTECT    0x08000000
#define SRR1_CAUSES     0x78000000

#define SEG_N           0x10000000      /* no-execute segment */

#define MMU_BAT_BLOCKS  7               /* DBAT0-6: 0x00000000 - 0x6fffffff */
#define MMU_BAT_END     (MMU_BAT_BLOCKS << 28)
#define MMU_TEST_SEG    10
#define MMU_TEST_EA     (MMU_TEST_SEG << 28)

#define PPC_ROM_BASE    0xfff00000
#define PPC_ROM_SIZE    0x20000         /* as in ldscript-ppc.lds */
#define PPC_STACK_SIZE  0x10000         /* Emu68 maps 64 KB below the ROM */

#define PAGE_MASK       0xfffff000

/* --- Registers --------------------------------------------------------------------------- */

static inline void setSR(ULONG segment, ULONG value)
{
    asm volatile("mtsrin %0,%1; isync" :: "r"(value), "r"(segment << 28) : "memory");
}

static inline ULONG getSR(ULONG segment)
{
    ULONG value;
    asm volatile("mfsrin %0,%1" : "=r"(value) : "r"(segment << 28));
    return value;
}

static inline void setSDR1(ULONG value)
{
    asm volatile("sync; mtspr 25,%0; isync" :: "r"(value) : "memory");
}

static inline ULONG getSDR1(void)
{
    ULONG value;
    asm volatile("mfspr %0,25" : "=r"(value));
    return value;
}

#define GET_BAT(upper, lower, u, l) \
    asm volatile("mfspr %0,%2; mfspr %1,%3" : "=r"(u), "=r"(l) : "i"(upper), "i"(lower))

/* Pairs 0-3 only: the ones a task may have of its own */
static void getBAT(int n, BOOL data, ULONG *upper, ULONG *lower)
{
    ULONG u = 0, l = 0;

    switch (n + (data ? 4 : 0))
    {
        case 0: GET_BAT(528, 529, u, l); break;
        case 1: GET_BAT(530, 531, u, l); break;
        case 2: GET_BAT(532, 533, u, l); break;
        case 3: GET_BAT(534, 535, u, l); break;
        case 4: GET_BAT(536, 537, u, l); break;
        case 5: GET_BAT(538, 539, u, l); break;
        case 6: GET_BAT(540, 541, u, l); break;
        case 7: GET_BAT(542, 543, u, l); break;
    }
    *upper = u;
    *lower = l;
}

/* Upper word cleared first, the pair is never half valid */
#define SET_BAT(upper, lower, u, l) \
    asm volatile("mtspr %0,%2; isync; mtspr %1,%3; mtspr %0,%4; isync" \
                 :: "i"(upper), "i"(lower), "r"(0), "r"(l), "r"(u) : "memory")

/* Pairs 0-3 are SPR 528-543, pairs 4-7 (750GX/FX) SPR 560-575 */
static void setBAT(int n, BOOL data, ULONG upper, ULONG lower)
{
    switch (n + (data ? 8 : 0))
    {
        case 0:  SET_BAT(528, 529, upper, lower); break;
        case 1:  SET_BAT(530, 531, upper, lower); break;
        case 2:  SET_BAT(532, 533, upper, lower); break;
        case 3:  SET_BAT(534, 535, upper, lower); break;
        case 4:  SET_BAT(560, 561, upper, lower); break;
        case 5:  SET_BAT(562, 563, upper, lower); break;
        case 6:  SET_BAT(564, 565, upper, lower); break;
        case 7:  SET_BAT(566, 567, upper, lower); break;
        case 8:  SET_BAT(536, 537, upper, lower); break;
        case 9:  SET_BAT(538, 539, upper, lower); break;
        case 10: SET_BAT(540, 541, upper, lower); break;
        case 11: SET_BAT(542, 543, upper, lower); break;
        case 12: SET_BAT(568, 569, upper, lower); break;
        case 13: SET_BAT(570, 571, upper, lower); break;
        case 14: SET_BAT(572, 573, upper, lower); break;
        case 15: SET_BAT(574, 575, upper, lower); break;
    }
}

/* Translation of the page is gone everywhere once this returns */
static inline void flushPage(ULONG ea)
{
    asm volatile("sync; tlbie %0; sync; tlbsync; sync" :: "r"(ea) : "memory");
}

/* --- Page table -------------------------------------------------------------------------- */

static inline ULONG vsidOf(ULONG ea)
{
    return getSR(ea >> 28) & 0x00ffffff;
}

static inline volatile ULONG *groupOf(ULONG htab, ULONG vsid, ULONG ea, BOOL secondary)
{
    ULONG hash = (vsid & 0x7ffff) ^ ((ea >> 12) & 0xffff);

    if (secondary)
        hash = ~hash;

    return (volatile ULONG *)(htab + ((hash & 0x3ff) << 6));
}

static inline ULONG tagOf(ULONG vsid, ULONG ea, BOOL secondary)
{
    return PTE_VALID | ((vsid & 0x00ffffff) << 7) | (secondary ? PTE_HASHID : 0) | ((ea >> 22) & 0x3f);
}

/* The PTE (word 0) of a page, or NULL */
static volatile ULONG *findPTE(ULONG htab, ULONG vsid, ULONG ea)
{
    for (int secondary = 0; secondary < 2; secondary++)
    {
        volatile ULONG *group = groupOf(htab, vsid, ea, secondary);
        const ULONG tag = tagOf(vsid, ea, secondary);

        for (int i = 0; i < 8; i++)
        {
            if (group[2 * i] == tag)
                return &group[2 * i];
        }
    }

    return NULL;
}

/*
    Effective address of the page an entry maps, from its group and API. The page index
    is exact, which is all tlbie needs; the segment is right for VSIDs below 16 (the
    VSID n of segment n), see MMUInit.
*/
static ULONG pageOfPTE(ULONG htab, volatile ULONG *pte)
{
    const ULONG word0 = pte[0];
    const ULONG vsid = (word0 >> 7) & 0x00ffffff;
    ULONG hash = ((ULONG)pte - htab) >> 6;

    if (word0 & PTE_HASHID)
        hash = ~hash;

    const ULONG index = ((word0 & 0x3f) << 10) | ((hash ^ vsid) & 0x3ff);

    return ((vsid & 15) << 28) | (index << 12);
}

/* The ROM and the boot stack are never evicted */
static BOOL lockedPTE(ULONG htab, volatile ULONG *pte)
{
    const ULONG vsid = (pte[0] >> 7) & 0x00ffffff;
    const ULONG page = pageOfPTE(htab, pte);

    return vsid == 15 && page >= PPC_ROM_BASE - PPC_STACK_SIZE && page < PPC_ROM_BASE + PPC_ROM_SIZE;
}

/* Remove an entry (word 0 first) and its translation */
static void dropPTE(ULONG htab, volatile ULONG *pte)
{
    const ULONG page = pageOfPTE(htab, pte);

    pte[0] = 0;
    flushPage(page);
}

/*
    Map the page at ea of segment VSID vsid with word 1 low (RPN, R, C, WIMG, PP). An entry
    of the page is replaced; otherwise a free slot of the primary, then of the secondary
    group is taken, and if both are full a primary entry is evicted (round robin).
*/
static void mapPage(struct PrivatePPCBase *PowerPCBase, ULONG vsid, ULONG ea, ULONG low)
{
    const ULONG htab = PowerPCBase->pp_MMUHTab;
    volatile ULONG *pte = findPTE(htab, vsid, ea);
    BOOL secondary = FALSE;

    if (pte)
    {
        secondary = (pte[0] & PTE_HASHID) != 0;
        dropPTE(htab, pte);
    }
    else
    {
        for (int s = 0; s < 2 && !pte; s++)
        {
            volatile ULONG *group = groupOf(htab, vsid, ea, s);

            for (int i = 0; i < 8; i++)
            {
                if (!(group[2 * i] & PTE_VALID))
                {
                    pte = &group[2 * i];
                    secondary = s;
                    break;
                }
            }
        }
    }

    if (!pte)
    {
        volatile ULONG *group = groupOf(htab, vsid, ea, FALSE);

        for (int tries = 0; tries < 8; tries++)
        {
            volatile ULONG *victim = &group[2 * (PowerPCBase->pp_MMUEvict++ & 7)];

            if (!lockedPTE(htab, victim))
            {
                dropPTE(htab, victim);
                PowerPCBase->pp_MMUEvicted++;
                pte = victim;
                break;
            }
        }

        if (!pte)
        {
            kprintf("[PPC] MMU: no PTE slot for %08x, VSID %06x\n", ea, vsid);
            return;
        }
    }

    pte[1] = low;
    asm volatile("eieio" ::: "memory");
    pte[0] = tagOf(vsid, ea, secondary);
    sync();
}

static void unmapPage(struct PrivatePPCBase *PowerPCBase, ULONG vsid, ULONG ea)
{
    volatile ULONG *pte = findPTE(PowerPCBase->pp_MMUHTab, vsid, ea);

    if (pte)
        dropPTE(PowerPCBase->pp_MMUHTab, pte);
}

/* Change word 1 of a mapped page, with the translation removed while doing so */
static void setPTELow(struct PrivatePPCBase *PowerPCBase, ULONG vsid, ULONG ea, ULONG low)
{
    volatile ULONG *pte = findPTE(PowerPCBase->pp_MMUHTab, vsid, ea);

    if (!pte)
        return;

    const ULONG word0 = pte[0];

    pte[0] = word0 & ~PTE_VALID;
    flushPage(ea);
    pte[1] = low;
    asm volatile("eieio" ::: "memory");
    pte[0] = word0;
    sync();
}

static ULONG getPTELow(struct PrivatePPCBase *PowerPCBase, ULONG vsid, ULONG ea)
{
    volatile ULONG *pte = findPTE(PowerPCBase->pp_MMUHTab, vsid, ea);

    return pte ? pte[1] : 0;
}

/* --- Setup ------------------------------------------------------------------------------- */

void MMUInit(struct PrivatePPCBase *PowerPCBase, ULONG htab, ULONG test)
{
    PowerPCBase->pp_MMUMsr = MSR_IR | MSR_DR;
    PowerPCBase->pp_MMUEvict = 0;
    PowerPCBase->pp_MMUEvicted = 0;
    PowerPCBase->pp_MMUPageFaults = 0;
    PowerPCBase->pp_MMUProbe = 0;

    if (htab & (MMU_HTAB_SIZE - 1) || htab + MMU_HTAB_SIZE > MMU_BAT_END ||
        test + MMU_TEST_PAGES * 4096 > MMU_BAT_END)
    {
        kprintf("[PPC] MMU: page table at %08x unusable, BATs only\n", htab);
        htab = 0;
        test = 0;
    }

    PowerPCBase->pp_MMUHTab = htab;
    PowerPCBase->pp_MMUTest = test;

    for (int n = 0; n < MMU_BAT_BLOCKS; n++)
    {
        const ULONG base = (ULONG)n << 28;

        setBAT(n, FALSE, base | BAT_BL_256M | BAT_VALID_SUPERVISOR | BAT_VALID_USER, base | PTE_M | PP_RW);
        setBAT(n, TRUE, base | BAT_BL_256M | BAT_VALID_SUPERVISOR | BAT_VALID_USER, base | PTE_M | PP_RW);
    }

    if (htab)
    {
        setBAT(7, FALSE, 0, 0);
        setBAT(7, TRUE, 0, 0);
    }
    else
    {
        setBAT(7, FALSE, 0xf0000000 | BAT_BL_256M | BAT_VALID_SUPERVISOR | BAT_VALID_USER, 0xf0000000 | PTE_M | PP_RW);
        setBAT(7, TRUE, 0xf0000000 | BAT_BL_256M | BAT_VALID_SUPERVISOR | BAT_VALID_USER, 0xf0000000 | PTE_M | PP_RW);
    }

    for (ULONG n = 0; n < 16; n++)
        setSR(n, SEG_KP | n);

    if (htab)
    {
        for (ULONG i = 0; i < MMU_HTAB_SIZE / 4; i++)
            ((volatile ULONG *)htab)[i] = 0;

        setSDR1(htab);

        for (ULONG page = PPC_ROM_BASE - PPC_STACK_SIZE; page < PPC_ROM_BASE; page += 4096)
            mapPage(PowerPCBase, vsidOf(page), page, page | PTE_M | PP_RW);
        for (ULONG page = PPC_ROM_BASE; page < PPC_ROM_BASE + PPC_ROM_SIZE; page += 4096)
            mapPage(PowerPCBase, vsidOf(page), page, page | PTE_M | PP_RO);
    }
    else
    {
        setSDR1(0);
    }

    /* The library's state, given to every new task and to the idle frame */
    for (int n = 0; n < 4; n++)
    {
        getBAT(n, FALSE, &PowerPCBase->pp_MMUBATs[n].ba_ibatu, &PowerPCBase->pp_MMUBATs[n].ba_ibatl);
        getBAT(n, TRUE, &PowerPCBase->pp_MMUBATs[n].ba_dbatu, &PowerPCBase->pp_MMUBATs[n].ba_dbatl);
    }
    for (ULONG n = 0; n < 16; n++)
        PowerPCBase->pp_MMUSegments[n] = getSR(n);
    PowerPCBase->pp_MMUSDR1 = getSDR1();

    setMSR(getMSR() | MSR_IR | MSR_DR);

    kprintf("[PPC] MMU: translation on, SDR1 %08x, BATs 0x00000000-0x%08x\n", htab, MMU_BAT_END - 1);
}

/* --- Per task state ---------------------------------------------------------------------- */

/*
    Every task has its own BAT0-3, segment registers and SDR1, as in WarpOS: a task may change them
    (iFUSION does for its guest), the other tasks and the kernel never see it. The kernel runs
    untranslated from the exception to the rfi, EA = PA for everything it touches, so it needs no
    MMU state of its own: the state of the interrupted task goes into its frame at the entry, the
    state of the frame that resumes is installed at the exit. Only what differs is written; on Emu68
    a write costs a trip to the main loop, a change drops the shadow tables.
*/

void MMUInitFrame(struct PrivatePPCBase *PowerPCBase, struct iframe *iframe)
{
    for (int n = 0; n < 4; n++)
        iframe->if_BATs[n] = PowerPCBase->pp_MMUBATs[n];
    for (int n = 0; n < 16; n++)
        iframe->if_Segments[n] = PowerPCBase->pp_MMUSegments[n];
    iframe->if_SDR1 = PowerPCBase->pp_MMUSDR1;
}

void MMUSaveState(struct PrivatePPCBase *PowerPCBase, struct iframe *iframe)
{
    (void)PowerPCBase;

    for (int n = 0; n < 4; n++)
    {
        getBAT(n, FALSE, &iframe->if_BATs[n].ba_ibatu, &iframe->if_BATs[n].ba_ibatl);
        getBAT(n, TRUE, &iframe->if_BATs[n].ba_dbatu, &iframe->if_BATs[n].ba_dbatl);
    }
    for (ULONG n = 0; n < 16; n++)
        iframe->if_Segments[n] = getSR(n);
    iframe->if_SDR1 = getSDR1();
}

void MMURestoreState(struct PrivatePPCBase *PowerPCBase, struct iframe *iframe, struct TaskPPC *task)
{
    for (int n = 0; n < 4; n++)
    {
        const struct BATArray *want = &iframe->if_BATs[n];
        ULONG u, l;

        getBAT(n, FALSE, &u, &l);
        if ((u != want->ba_ibatu) || (l != want->ba_ibatl))
            setBAT(n, FALSE, want->ba_ibatu, want->ba_ibatl);

        getBAT(n, TRUE, &u, &l);
        if ((u != want->ba_dbatu) || (l != want->ba_dbatl))
            setBAT(n, TRUE, want->ba_dbatu, want->ba_dbatl);
    }

    for (ULONG n = 0; n < 16; n++)
    {
        if (getSR(n) != iframe->if_Segments[n])
            setSR(n, iframe->if_Segments[n]);
    }

    /*
        tp_Table: the task's page table, a bare HTABORG, set through the WarpOS contract; it wins over
        the SDR1 the task was interrupted with. HTABMASK is the library's.

        No tlbie loop after a change, although a real 750 needs one: on Emu68 a new SDR1 drops all
        translations, data and code, by itself (ppc_mmu_work).
    */
    ULONG sdr1 = iframe->if_SDR1;

    if (task && task->tp_Table)
        sdr1 = ((ULONG)task->tp_Table & 0xffff0000) | (PowerPCBase->pp_MMUSDR1 & 0x1ff);

    if (getSDR1() != sdr1)
        setSDR1(sdr1);
}

/* Demand paging only for accesses under the library's own page table and segment register */
static BOOL libraryTranslation(struct PrivatePPCBase *PowerPCBase, ULONG ea)
{
    return getSDR1() == PowerPCBase->pp_MMUSDR1 && getSR(ea >> 28) == PowerPCBase->pp_MMUSegments[ea >> 28];
}

/* --- Faults ------------------------------------------------------------------------------ */

BOOL MMUDataFault(struct PrivatePPCBase *PowerPCBase, struct iframe *iframe)
{
    const ULONG dar = iframe->if_Context.ec_DAR;
    const ULONG dsisr = iframe->if_Context.ec_DSISR;

    if (PowerPCBase->pp_MMUProbe)
    {
        /* The probed access is a single load or store, it is skipped. The first fault is recorded */
        if (PowerPCBase->pp_MMUProbeHits++ == 0)
        {
            PowerPCBase->pp_MMUProbeDAR = dar;
            PowerPCBase->pp_MMUProbeDSISR = dsisr;
        }
        iframe->if_Context.ec_UPC.ec_SRR0 += 4;

        /* Probe of user mode code: back to supervisor mode (see probeUserCall) */
        if (PowerPCBase->pp_MMUProbe == 2)
            iframe->if_Context.ec_SRR1 &= ~MSR_PR;
        return TRUE;
    }

    /*
        A task under a translation of its own (iFUSION's guest) gets its faults reported to its
        handlers: the library's table is not the one searched.
    */
    if (!PowerPCBase->pp_MMUHTab || !(dsisr & DSISR_NOT_FOUND) || (dar >> 28) == MMU_TEST_SEG ||
        !libraryTranslation(PowerPCBase, dar))
        return FALSE;

    const ULONG page = dar & PAGE_MASK;

    mapPage(PowerPCBase, vsidOf(page), page, page | PTE_M | PP_RW);

    const ULONG n = ++PowerPCBase->pp_MMUPageFaults;

    if (n <= 8 || (n & (n - 1)) == 0)
        kprintf("[PPC] MMU: page fault %d at %08x (%s, pc %08x), %d evicted\n", n, dar,
            (dsisr & DSISR_STORE) ? "store" : "load", iframe->if_Context.ec_UPC.ec_SRR0,
            PowerPCBase->pp_MMUEvicted);

    return TRUE;
}

BOOL MMUInstFault(struct PrivatePPCBase *PowerPCBase, struct iframe *iframe)
{
    const ULONG ea = iframe->if_Context.ec_UPC.ec_SRR0;
    const ULONG cause = iframe->if_Context.ec_SRR1 & SRR1_CAUSES;

    /* The causes are not MSR bits, rfi must not see them */
    iframe->if_Context.ec_SRR1 &= ~SRR1_CAUSES;

    if (PowerPCBase->pp_MMUProbe)
    {
        /* The probed code was called with bctrl or rfi: continue as if it had returned */
        if (PowerPCBase->pp_MMUProbeHits++ == 0)
        {
            PowerPCBase->pp_MMUProbeDAR = ea;
            PowerPCBase->pp_MMUProbeDSISR = cause;
        }
        iframe->if_Context.ec_UPC.ec_SRR0 = iframe->if_Context.ec_LR;

        if (PowerPCBase->pp_MMUProbe == 2)
            iframe->if_Context.ec_SRR1 &= ~MSR_PR;
        return TRUE;
    }

    if (!PowerPCBase->pp_MMUHTab || !(cause & SRR1_NOT_FOUND) || (ea >> 28) == MMU_TEST_SEG ||
        !libraryTranslation(PowerPCBase, ea))
    {
        iframe->if_Context.ec_SRR1 |= cause;
        return FALSE;
    }

    const ULONG page = ea & PAGE_MASK;

    mapPage(PowerPCBase, vsidOf(page), page, page | PTE_M | PP_RW);

    const ULONG n = ++PowerPCBase->pp_MMUPageFaults;

    if (n <= 8 || (n & (n - 1)) == 0)
        kprintf("[PPC] MMU: page fault %d at %08x (code), %d evicted\n", n, ea, PowerPCBase->pp_MMUEvicted);

    return TRUE;
}

/* --- Boot tests -------------------------------------------------------------------------- */

/* 1 if the access went through, 0 if it took a DSI (pp_MMUProbeDAR/DSISR tell which) */
static __attribute__((noinline)) int probeLoad(struct PrivatePPCBase *PowerPCBase, ULONG ea, ULONG *value)
{
    volatile struct PrivatePPCBase *base = PowerPCBase;
    ULONG v = 0x5eed5eed;

    base->pp_MMUProbeHits = 0;
    base->pp_MMUProbeDAR = 0;
    base->pp_MMUProbeDSISR = 0;
    base->pp_MMUProbe = 1;
    sync();
    asm volatile("lwz %0,0(%1)" : "+r"(v) : "b"(ea) : "memory");
    base->pp_MMUProbe = 0;

    *value = v;
    return base->pp_MMUProbeHits == 0;
}

static __attribute__((noinline)) int probeStore(struct PrivatePPCBase *PowerPCBase, ULONG ea, ULONG value)
{
    volatile struct PrivatePPCBase *base = PowerPCBase;

    base->pp_MMUProbeHits = 0;
    base->pp_MMUProbeDAR = 0;
    base->pp_MMUProbeDSISR = 0;
    base->pp_MMUProbe = 1;
    sync();
    asm volatile("stw %0,0(%1)" :: "r"(value), "b"(ea) : "memory");
    base->pp_MMUProbe = 0;

    return base->pp_MMUProbeHits == 0;
}

/* Call code at ea with bctrl; 1 and its r3 if it ran, 0 if it took an ISI (pp_MMUProbeDAR/DSISR: SRR0, cause) */
static __attribute__((noinline)) int probeCall(struct PrivatePPCBase *PowerPCBase, ULONG ea, ULONG *result)
{
    volatile struct PrivatePPCBase *base = PowerPCBase;
    ULONG r3 = 0x5eed5eed;

    base->pp_MMUProbeHits = 0;
    base->pp_MMUProbeDAR = 0;
    base->pp_MMUProbeDSISR = 0;
    base->pp_MMUProbe = 1;
    sync();
    asm volatile("mr 3,%0; mtctr %1; bctrl; mr %0,3" : "+r"(r3) : "r"(ea) : "r3", "ctr", "lr", "memory");
    base->pp_MMUProbe = 0;

    *result = r3;
    return base->pp_MMUProbeHits == 0;
}

/*
    Call code at ea in user mode: rfi with MSR[PR] set and LR pointing behind it. Whatever happens, a
    load from the unmapped trap address follows in user mode or, after an ISI the handler returned
    from, in supervisor mode; its DSI brings the probe back to supervisor mode. The first fault is
    recorded: the ISI if the code may not run in user mode, the trap DSI if it ran.
*/
static __attribute__((noinline)) void probeUserCall(struct PrivatePPCBase *PowerPCBase, ULONG ea, ULONG trap, ULONG *result)
{
    volatile struct PrivatePPCBase *base = PowerPCBase;
    ULONG r3 = 0x5eed5eed;

    base->pp_MMUProbeHits = 0;
    base->pp_MMUProbeDAR = 0;
    base->pp_MMUProbeDSISR = 0;
    base->pp_MMUProbe = 2;
    sync();
    asm volatile(
        "mr     3,%0            \n"
        "lis    0,1f@h          \n"
        "ori    0,0,1f@l        \n"
        "mtlr   0               \n"
        "mtsrr0 %1              \n"
        "mfmsr  0               \n"
        "ori    0,0,%3          \n"
        "mtsrr1 0               \n"
        "rfi                    \n"
        "1: lwz 0,0(%2)         \n"
        "mr     %0,3            \n"
        : "+r"(r3) : "r"(ea), "b"(trap), "i"(MSR_PR) : "r0", "r3", "lr", "memory");
    base->pp_MMUProbe = 0;

    *result = r3;
}

enum CacheOp { OP_DCBST, OP_DCBF, OP_DCBZ };

/* One cache instruction at ea: 1 if it went through, 0 if it took a DSI */
static __attribute__((noinline)) int probeCache(struct PrivatePPCBase *PowerPCBase, ULONG ea, enum CacheOp op)
{
    volatile struct PrivatePPCBase *base = PowerPCBase;

    base->pp_MMUProbeHits = 0;
    base->pp_MMUProbeDAR = 0;
    base->pp_MMUProbeDSISR = 0;
    base->pp_MMUProbe = 1;
    sync();
    switch (op)
    {
        case OP_DCBST: asm volatile("dcbst 0,%0" :: "b"(ea) : "memory"); break;
        case OP_DCBF:  asm volatile("dcbf 0,%0" :: "b"(ea) : "memory"); break;
        case OP_DCBZ:  asm volatile("dcbz 0,%0" :: "b"(ea) : "memory"); break;
    }
    base->pp_MMUProbe = 0;

    return base->pp_MMUProbeHits == 0;
}

/* li r3,value; blr at page + offset, made visible to instruction fetch */
static void putCode(ULONG page, ULONG offset, UWORD value)
{
    volatile ULONG *code = (volatile ULONG *)(page + offset);

    code[0] = 0x38600000 | value;
    code[1] = 0x4e800020;
    asm volatile("dcbst 0,%0; sync; icbi 0,%0; isync" :: "r"(code) : "memory");
}

struct TestState {
    struct PrivatePPCBase * base;
    ULONG                   page[MMU_TEST_PAGES];
    int                     run;
    int                     failed;
};

static void check(struct TestState *t, const char *what, BOOL ok)
{
    t->run++;

    if (!ok)
    {
        t->failed++;
        kprintf("[PPC] MMU test %d FAILED: %s (DAR %08x DSISR %08x)\n", t->run, what,
            t->base->pp_MMUProbeDAR, t->base->pp_MMUProbeDSISR);
    }
}

static inline ULONG pattern(int page, int word)
{
    return 0xa5000000 | (page << 16) | word;
}

/* Fault with this DSISR at this address */
static BOOL faulted(struct TestState *t, int went_through, ULONG dar, ULONG dsisr)
{
    return !went_through && t->base->pp_MMUProbeHits == 1 &&
        t->base->pp_MMUProbeDAR == dar && t->base->pp_MMUProbeDSISR == dsisr;
}

/* Load through ea gives this word */
static BOOL loads(struct TestState *t, ULONG ea, ULONG expected)
{
    ULONG value;

    return probeLoad(t->base, ea, &value) && value == expected;
}

void MMUTest(struct PrivatePPCBase *PowerPCBase)
{
    struct TestState t;
    const ULONG vsid = MMU_TEST_SEG;
    const ULONG sr = SEG_KP | vsid;
    const ULONG ea0 = MMU_TEST_EA, ea1 = ea0 + 0x1000, ea2 = ea0 + 0x2000, ea3 = ea0 + 0x3000;
    ULONG value;

    if (!PowerPCBase->pp_MMUHTab)
    {
        kprintf("[PPC] MMU tests skipped, no page table\n");
        return;
    }

    t.base = PowerPCBase;
    t.run = 0;
    t.failed = 0;

    for (int i = 0; i < MMU_TEST_PAGES; i++)
    {
        t.page[i] = PowerPCBase->pp_MMUTest + 4096 * i;

        for (int w = 0; w < 1024; w++)
            ((volatile ULONG *)t.page[i])[w] = pattern(i, w);
    }
    sync();

    kprintf("[PPC] MMU tests, pages %08x-%08x\n", t.page[0], t.page[MMU_TEST_PAGES - 1] + 4095);

    /* Nothing mapped in the test segment */
    check(&t, "missing page, load", faulted(&t, probeLoad(PowerPCBase, ea0 + 4, &value), ea0 + 4, DSISR_NOT_FOUND));
    check(&t, "missing page, store", faulted(&t, probeStore(PowerPCBase, ea0 + 8, 1), ea0 + 8, DSISR_NOT_FOUND | DSISR_STORE));

    /* Read/write page: R on the first load, C only on the first store */
    mapPage(PowerPCBase, vsid, ea0, t.page[0] | PTE_M | PP_RW);
    check(&t, "page load", loads(&t, ea0 + 4, pattern(0, 1)));
    check(&t, "R set by load, C not", (getPTELow(PowerPCBase, vsid, ea0) & (PTE_REFERENCED | PTE_CHANGED)) == PTE_REFERENCED);
    check(&t, "page store", probeStore(PowerPCBase, ea0 + 8, 0xcafef00d) &&
        ((volatile ULONG *)t.page[0])[2] == 0xcafef00d);
    check(&t, "C set by store", (getPTELow(PowerPCBase, vsid, ea0) & (PTE_REFERENCED | PTE_CHANGED)) == (PTE_REFERENCED | PTE_CHANGED));

    /* Read only page */
    mapPage(PowerPCBase, vsid, ea1, t.page[1] | PTE_M | PP_RO);
    check(&t, "read only page, load", loads(&t, ea1 + 12, pattern(1, 3)));
    check(&t, "read only page, store", faulted(&t, probeStore(PowerPCBase, ea1 + 12, 2), ea1 + 12, DSISR_PROTECT | DSISR_STORE));
    check(&t, "read only page unchanged", ((volatile ULONG *)t.page[1])[3] == pattern(1, 3));
    check(&t, "C not set by refused store", !(getPTELow(PowerPCBase, vsid, ea1) & PTE_CHANGED));

    /* Keys: PP 0 is read/write with key 0, no access with key 1 (Ks set) */
    mapPage(PowerPCBase, vsid, ea2, t.page[2] | PTE_M | PP_NONE);
    check(&t, "PP 0 with key 0", loads(&t, ea2 + 16, pattern(2, 4)));
    setSR(MMU_TEST_SEG, sr | SEG_KS);
    check(&t, "PP 0 with key 1, load", faulted(&t, probeLoad(PowerPCBase, ea2 + 16, &value), ea2 + 16, DSISR_PROTECT));
    setPTELow(PowerPCBase, vsid, ea2, t.page[2] | PTE_M | PP_RO_KEY1);
    check(&t, "PP 1 with key 1, load", loads(&t, ea2 + 16, pattern(2, 4)));
    check(&t, "PP 1 with key 1, store", faulted(&t, probeStore(PowerPCBase, ea2 + 16, 3), ea2 + 16, DSISR_PROTECT | DSISR_STORE));
    setSR(MMU_TEST_SEG, sr);

    /* Secondary group: the primary one is full of entries of other pages */
    {
        volatile ULONG *group = groupOf(PowerPCBase->pp_MMUHTab, vsid, ea3, FALSE);
        ULONG saved[16];

        for (int i = 0; i < 16; i++)
            saved[i] = group[i];
        for (int i = 0; i < 8; i++)
        {
            group[2 * i + 1] = t.page[0] | PTE_M | PP_RW;
            group[2 * i] = tagOf(0x7ff00 + i, ea3, FALSE);
        }
        sync();

        mapPage(PowerPCBase, vsid, ea3, t.page[3] | PTE_M | PP_RW);
        volatile ULONG *pte = findPTE(PowerPCBase->pp_MMUHTab, vsid, ea3);

        check(&t, "entry in secondary group", pte && (pte[0] & PTE_HASHID));
        check(&t, "secondary group load", loads(&t, ea3 + 20, pattern(3, 5)));

        for (int i = 0; i < 8; i++)
            dropPTE(PowerPCBase->pp_MMUHTab, &group[2 * i]);
        for (int i = 0; i < 16; i++)
            group[i] = saved[i];
        sync();
    }

    /* A page moved to another physical page (tlbie) */
    mapPage(PowerPCBase, vsid, ea0, t.page[2] | PTE_M | PP_RW);
    check(&t, "remapped page", loads(&t, ea0 + 4, pattern(2, 1)));

    /* Another VSID in the segment register selects other entries */
    mapPage(PowerPCBase, 0x123, ea0, t.page[3] | PTE_M | PP_RW);
    setSR(MMU_TEST_SEG, SEG_KP | 0x123);
    check(&t, "other VSID", loads(&t, ea0 + 4, pattern(3, 1)));
    setSR(MMU_TEST_SEG, sr);
    check(&t, "VSID back", loads(&t, ea0 + 4, pattern(2, 1)));

    /* A BAT wins over the page table: 128 KB of chip RAM at the test address, read only */
    {
        ULONG chip = 4;                 /* ExecBase pointer; not a constant for GCC's bounds checks */
        asm("" : "+r"(chip));

        setBAT(7, TRUE, ea0 | BAT_BL_128K | BAT_VALID_SUPERVISOR, 0x00000000 | PTE_M | PP_RO_KEY1);
        check(&t, "BAT before page table", loads(&t, ea0 + 4, *(volatile ULONG *)chip));
    }
    check(&t, "read only BAT, store", faulted(&t, probeStore(PowerPCBase, ea0 + 4, 4), ea0 + 4, DSISR_PROTECT | DSISR_STORE));
    setBAT(7, TRUE, 0, 0);
    check(&t, "BAT removed", loads(&t, ea0 + 4, pattern(2, 1)));

    /* R and C cleared by the kernel are set again */
    setPTELow(PowerPCBase, vsid, ea0, t.page[2] | PTE_M | PP_RW);
    check(&t, "R after reset", loads(&t, ea0 + 4, pattern(2, 1)) &&
        (getPTELow(PowerPCBase, vsid, ea0) & (PTE_REFERENCED | PTE_CHANGED)) == PTE_REFERENCED);
    check(&t, "C after reset", probeStore(PowerPCBase, ea0 + 8, 0x600dc0de) &&
        (getPTELow(PowerPCBase, vsid, ea0) & PTE_CHANGED) && ((volatile ULONG *)t.page[2])[2] == 0x600dc0de);

    /* Task switches reload the segment registers with the same values */
    for (int i = 0; i < 1000; i++)
        for (ULONG n = 0; n < 16; n++)
            setSR(n, getSR(n));
    check(&t, "same segment registers reloaded", loads(&t, ea0 + 4, pattern(2, 1)));

    /*
        Eviction: 20 pages of different VSIDs, all with the same primary (and secondary)
        group. 16 slots, the first four entries are evicted.
    */
    {
        const ULONG evicted = PowerPCBase->pp_MMUEvicted;
        BOOL ok = TRUE;

        for (ULONG i = 0; i < 20; i++)
        {
            const ULONG v = 0x200 + i;
            const ULONG ea = MMU_TEST_EA | (((v ^ 0x2aa) & 0x3ff) << 12);

            setSR(MMU_TEST_SEG, SEG_KP | v);
            mapPage(PowerPCBase, v, ea, t.page[i & 3] | PTE_M | PP_RO);
            ok = ok && loads(&t, ea + 24, pattern(i & 3, 6));
        }
        check(&t, "pages of one group", ok);
        check(&t, "four entries evicted", PowerPCBase->pp_MMUEvicted - evicted == 4);

        ok = TRUE;
        for (ULONG i = 12; i < 20; i++)
        {
            const ULONG v = 0x200 + i;
            const ULONG ea = MMU_TEST_EA | (((v ^ 0x2aa) & 0x3ff) << 12);

            setSR(MMU_TEST_SEG, SEG_KP | v);
            ok = ok && loads(&t, ea + 24, pattern(i & 3, 6));
        }
        check(&t, "last eight still mapped", ok);

        {
            const ULONG v = 0x200;
            const ULONG ea = MMU_TEST_EA | (((v ^ 0x2aa) & 0x3ff) << 12);

            setSR(MMU_TEST_SEG, SEG_KP | v);
            check(&t, "evicted page faults", faulted(&t, probeLoad(PowerPCBase, ea + 24, &value), ea + 24, DSISR_NOT_FOUND));
        }

        for (ULONG i = 0; i < 20; i++)
        {
            const ULONG v = 0x200 + i;
            unmapPage(PowerPCBase, v, MMU_TEST_EA | (((v ^ 0x2aa) & 0x3ff) << 12));
        }
        setSR(MMU_TEST_SEG, sr);
    }

    unmapPage(PowerPCBase, vsid, ea0);
    unmapPage(PowerPCBase, vsid, ea1);
    unmapPage(PowerPCBase, vsid, ea2);
    unmapPage(PowerPCBase, vsid, ea3);
    unmapPage(PowerPCBase, 0x123, ea0);
    check(&t, "unmapped again", faulted(&t, probeLoad(PowerPCBase, ea0 + 4, &value), ea0 + 4, DSISR_NOT_FOUND));

    /*
        Instruction side: code reached through the page table and an IBAT, at addresses that are not
        one to one, and ISI causes. Every change of the translation goes with tlbie, mtsr or an IBAT
        write, after which code must come from the new translation.
    */
    {
        const ULONG code_ea = ea0 + 0x800;
        const ULONG block_ea = MMU_TEST_EA + 0x100000;      /* 128 KB aligned, no PTE there */
        const ULONG ibat_code = block_ea + (t.page[2] & 0x1f000) + 0x800;

        putCode(t.page[0], 0x800, 0x1234);
        putCode(t.page[1], 0x800, 0x5678);
        putCode(t.page[2], 0x800, 0x1abc);

        check(&t, "code, missing page", faulted(&t, probeCall(PowerPCBase, code_ea, &value), code_ea, SRR1_NOT_FOUND));

        mapPage(PowerPCBase, vsid, ea0, t.page[0] | PTE_M | PP_RW);
        check(&t, "code through page table", probeCall(PowerPCBase, code_ea, &value) && value == 0x1234);
        check(&t, "R set by fetch", getPTELow(PowerPCBase, vsid, ea0) & PTE_REFERENCED);

        mapPage(PowerPCBase, vsid, ea0, t.page[1] | PTE_M | PP_RW);
        check(&t, "code remapped (tlbie)", probeCall(PowerPCBase, code_ea, &value) && value == 0x5678);

        setSR(MMU_TEST_SEG, sr | SEG_N);
        check(&t, "no-execute segment", faulted(&t, probeCall(PowerPCBase, code_ea, &value), code_ea, SRR1_NO_EXECUTE));
        setSR(MMU_TEST_SEG, sr);
        check(&t, "execute again", probeCall(PowerPCBase, code_ea, &value) && value == 0x5678);

        setPTELow(PowerPCBase, vsid, ea0, t.page[1] | PTE_M | PP_NONE);
        setSR(MMU_TEST_SEG, sr | SEG_KS);
        check(&t, "code, no access with key 1", faulted(&t, probeCall(PowerPCBase, code_ea, &value), code_ea, SRR1_PROTECT));
        setSR(MMU_TEST_SEG, sr);

        setBAT(7, FALSE, block_ea | BAT_BL_128K | BAT_VALID_SUPERVISOR, (t.page[2] & ~0x1ffff) | PTE_M | PP_RO_KEY1);
        check(&t, "code through IBAT", probeCall(PowerPCBase, ibat_code, &value) && value == 0x1abc);
        setBAT(7, FALSE, 0, 0);
        check(&t, "IBAT removed", faulted(&t, probeCall(PowerPCBase, ibat_code, &value), ibat_code, SRR1_NOT_FOUND));

        unmapPage(PowerPCBase, vsid, ea0);
        check(&t, "code page unmapped", faulted(&t, probeCall(PowerPCBase, code_ea, &value), code_ea, SRR1_NOT_FOUND));
    }

    /*
        Privilege: PP 0 is read/write for key 0 (supervisor, Ks = 0) and no access for key 1 (user,
        Kp = 1). Code that ran in supervisor mode must not run in user mode afterwards: the unit
        made for supervisor mode is not used for user mode.
    */
    {
        const ULONG code_ea = ea0 + 0x800;
        const ULONG trap = MMU_TEST_EA + 0x200000;

        mapPage(PowerPCBase, vsid, ea0, t.page[0] | PTE_M | PP_NONE);
        check(&t, "supervisor-only code, supervisor", probeCall(PowerPCBase, code_ea, &value) && value == 0x1234);

        probeUserCall(PowerPCBase, code_ea, trap, &value);
        check(&t, "supervisor-only code, user",
            PowerPCBase->pp_MMUProbeDAR == code_ea && PowerPCBase->pp_MMUProbeDSISR == SRR1_PROTECT && value != 0x1234);
        check(&t, "back in supervisor mode", !(getMSR() & MSR_PR));

        setPTELow(PowerPCBase, vsid, ea0, t.page[0] | PTE_M | PP_RW);
        probeUserCall(PowerPCBase, code_ea, trap, &value);
        check(&t, "user code, user",
            PowerPCBase->pp_MMUProbeDAR == trap && PowerPCBase->pp_MMUProbeDSISR == DSISR_NOT_FOUND && value == 0x1234);

        unmapPage(PowerPCBase, vsid, ea0);
    }

    /* Cache instructions are translated: dcbst and dcbf like loads, dcbz like a store */
    {
        volatile ULONG *page = (volatile ULONG *)t.page[3];
        BOOL zeroed = TRUE;

        check(&t, "dcbst, missing page", faulted(&t, probeCache(PowerPCBase, ea0 + 0x40, OP_DCBST), ea0 + 0x40, DSISR_NOT_FOUND));
        check(&t, "dcbf, missing page", faulted(&t, probeCache(PowerPCBase, ea0 + 0x40, OP_DCBF), ea0 + 0x40, DSISR_NOT_FOUND));
        check(&t, "dcbz, missing page", faulted(&t, probeCache(PowerPCBase, ea0 + 0x40, OP_DCBZ), ea0 + 0x40, DSISR_NOT_FOUND | DSISR_STORE));

        mapPage(PowerPCBase, vsid, ea0, t.page[3] | PTE_M | PP_RW);
        check(&t, "dcbst, page not touched yet", probeCache(PowerPCBase, ea0 + 0x40, OP_DCBST));
        check(&t, "dcbf, page not touched yet", probeCache(PowerPCBase, ea0 + 0x40, OP_DCBF));
        check(&t, "dcbz on a fresh page", probeCache(PowerPCBase, ea0 + 0x40, OP_DCBZ));

        for (int w = 16; w < 24; w++)
            zeroed = zeroed && page[w] == 0;
        check(&t, "dcbz cleared 32 bytes", zeroed && page[15] == pattern(3, 15) && page[24] == pattern(3, 24));
        check(&t, "C set by dcbz", getPTELow(PowerPCBase, vsid, ea0) & PTE_CHANGED);

        unmapPage(PowerPCBase, vsid, ea0);
    }

    kprintf("[PPC] MMU tests: %d of %d passed\n", t.run - t.failed, t.run);
}

#endif /* HAVE_MMU */
