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

#ifndef _SUPPORT_H
#define _SUPPORT_H

#include <exec/types.h>
#include "../src/libstructs.h"
#include "../src/powerpc.h"

#define DFUNC(x) /* x */
#define DERR(x) x
#define D(x) x
#define DTRACE(x) /* x */

#define __used__ __attribute__((__used__))

void kprintf(const char * format, ...);
int strcmp(const char *s1, const char *s2);
char * strcpy(char *s1, const char *s2);

#define MSR_LE      0x000001
#define MSR_RI      0x000002
#define MSR_DR      0x000010
#define MSR_IR      0x000020
#define MSR_IP      0x000040
#define MSR_FE1     0x000100
#define MSR_BE      0x000200
#define MSR_SE      0x000400
#define MSR_FE0     0x000800
#define MSR_ME      0x001000
#define MSR_FP      0x002000
#define MSR_PR      0x004000
#define MSR_EE      0x008000
#define MSR_ILE     0x010000
#define MSR_POW     0x040000

#define SPR_BASEREG 944

/*
    SPRG0-3 ARE NOT ALL OURS. iFUSION's guest exception trampoline does "mfspr r1,SPRG0",
    writes four words at 0(r1)..12(r1) and "mtspr SPRG1,r1", as under WarpOS, where SPRG0
    is a pointer set once at init and exception entry never writes it (Dennis van der
    Boon's library, constantsppc.i ZP_EXCSRR0). So:
      - SRR0 and SRR1 are staged in Emu68's KSCRATCH0/1 (SPR 945/946), not SPRG0/1;
      - SPRG0 points at SPRG0_SCRATCH, 32 bytes at the top of the boot stack, and is
        never written after Start();
      - SPRG2 (LR) and SPRG3 (r0) stay the entry's scratch, iFUSION does not use them.
*/
#define SPR_SRR0SAVE    945             /* KSCRATCH0 */
#define SPR_SRR1SAVE    946             /* KSCRATCH1 */

/*
    The boot stack: 64 KB below the ROM, r1 = 0xffefff00 at reset (init.c), kept safe by
    Emu68. After boot it is the kernel's stack: the idle loop runs on it from KSTACK_TOP,
    and an exception from a task switches to it (ExceptionEntry), because a task's r1
    need not be usable by the kernel: iFUSION's guest runs with its own r1, a guest
    address. An exception whose r1 is already in [KSTACK_LOW, KSTACK_TOP] (nested, or
    from the idle loop) stays on that r1. The idle loop and an exception from a task never
    use the stack at the same time: idle is always restarted fresh (ResetIdleFrame).
*/
#define KSTACK_LOW      0xffef0000
#define KSTACK_TOP      (0xffefff00 - 64)
#define SPRG0_SCRATCH   0xffefffe0      /* 32 bytes, above Start()'s frame at 0xffefff00 */


static inline __attribute__((always_inline)) uint64_t BE64(uint64_t x)
{
    return x;
}

static inline __attribute__((always_inline)) uint64_t LE64(uint64_t x)
{
    return __builtin_bswap64(x);
}

static inline __attribute__((always_inline)) uint32_t BE32(uint32_t x)
{
    return x;
}

static inline __attribute__((always_inline)) uint32_t LE32(uint32_t x)
{
    return __builtin_bswap32(x);
}

static inline __attribute__((always_inline)) uint16_t BE16(uint16_t x)
{
    return x;
}

static inline __attribute__((always_inline)) uint16_t LE16(uint16_t x)
{
    return __builtin_bswap16(x);
}


static inline uint32_t rd32le(uint32_t iobase) {
    return LE32(*(volatile uint32_t *)(iobase));
}

static inline uint32_t rd32be(uint32_t iobase) {
    return BE32(*(volatile uint32_t *)(iobase));
}

static inline uint16_t rd16le(uint32_t iobase) {
    return LE16(*(volatile uint16_t *)(iobase));
}

static inline uint16_t rd16be(uint32_t iobase) {
    return BE16(*(volatile uint16_t *)(iobase));
}

static inline uint8_t rd8(uint32_t iobase) {
    return *(volatile uint8_t *)(iobase);
}

static inline void wr32le(uint32_t iobase, uint32_t value) {
    *(volatile uint32_t *)(iobase) = LE32(value);
}

static inline void wr32be(uint32_t iobase, uint32_t value) {
    *(volatile uint32_t *)(iobase) = BE32(value);
}

static inline void wr16le(uint32_t iobase, uint16_t value) {
    *(volatile uint16_t *)(iobase) = LE16(value);
}

static inline void wr16be(uint32_t iobase, uint16_t value) {
    *(volatile uint16_t *)(iobase) = BE16(value);
}

static inline void wr8(uint32_t iobase, uint8_t value) {
    *(volatile uint8_t *)(iobase) = value;
}

static inline void sync()
{
    asm volatile("sync":::"memory");
}

static inline void lwsync()
{
    asm volatile("lwsync":::"memory");
}

static inline void isync()
{
    asm volatile("isync");
}

static inline APTR getBASE()
{
    APTR base;
    asm volatile("mfspr %0, %1":"=r"(base):"i"(SPR_BASEREG));
    return base;
}

static inline void setBASE(APTR base)
{
    asm volatile("mtspr %0, %1"::"i"(SPR_BASEREG), "r"(base));
}

static inline ULONG getDEC()
{
    ULONG dec;
    asm volatile("mfdec %0":"=r"(dec));
    return dec;
}
static inline void setDEC(ULONG dec)
{
    asm volatile("mtdec %0"::"r"(dec));
}

static inline ULONG getCNTFRQ()
{
    ULONG cntfrq;
    asm volatile("mfspr %0, 904":"=r"(cntfrq));
    return cntfrq;
}

static inline ULONG getPVR()
{
    ULONG pvr;
    asm volatile("mfspr %0, 287":"=r"(pvr));
    return pvr;
}

static inline ULONG getTBL()
{
    ULONG tbl;
    asm volatile("mftbl %0":"=r"(tbl));
    return tbl;
}

static inline ULONG getTBU()
{
    ULONG tbl;
    asm volatile("mftbu %0":"=r"(tbl));
    return tbl;
}

static inline ULONG getMSR()
{
    ULONG msr;
    asm volatile("mfmsr %0":"=r"(msr));
    return msr;
}

static inline void setMSR(ULONG msr)
{
    asm volatile("mtmsr %0; isync"::"r"(msr));
}

static inline ULONG getR2()
{
    ULONG r2;
    asm volatile("mr %0,%%r2":"=r"(r2));
    return r2;
}

static inline ULONG SystemCall(struct SysCall *sysCall)
{
    register ULONG ret asm("r3");
    register APTR sc asm("r3") = sysCall;

    asm volatile("sc":"+r"(ret):"r"(sc):"cr0", "memory");

    return ret;
}

static inline ULONG roll(ULONG value, ULONG shift)
{
    asm volatile("rlwnm %0, %0, %1, 0, 31":"+r"(value):"r"(shift));
    return value;
}

size_t strlen(const char * str);

void LockMutexPPC(volatile ULONG *mutex);
LONG TryMutexPPC(volatile ULONG *mutex);
void FreeMutexPPC(volatile ULONG *mutex);
void CauseDECInterrupt(struct PrivatePPCBase* PowerPCBase);
ULONG CheckExcSignal(struct PrivatePPCBase* PowerPCBase, struct TaskPPC* myTask, ULONG signal);
void InsertOnPri(struct PrivatePPCBase* PowerPCBase, struct List* list, struct TaskPPC* myTask);
APTR AllocVec68K(struct PrivatePPCBase* PowerPCBase, ULONG size, ULONG flags);
void FreeVec68K(struct PrivatePPCBase* PowerPCBase, APTR memBlock);
void  HaltError(ULONG);
void KillTask(struct PrivatePPCBase* PowerPCBase, struct MsgFrame* myFrame);
static inline void __attribute__((noreturn)) TaskHalt(void)
{
    asm volatile("\n1: b 1b");
    __builtin_unreachable();
}
LONG IntWaitFor68K(struct PrivatePPCBase* PowerPCBase, struct PPCArgs* PPStruct);
void SetupRunPPC(struct PrivatePPCBase* PowerPCBase, struct MsgFrame* myFrame, BOOL nested);
APTR AllocatePPC(struct PrivatePPCBase* PowerPCBase, struct MemHeader* memHeader, ULONG byteSize, ULONG flags);
ULONG DeallocatePPC(struct PrivatePPCBase* PowerPCBase, struct MemHeader* memHeader, APTR memoryBlock, ULONG byteSize);
void MergeIntMsgs(struct PrivatePPCBase* PowerPCBase, struct MsgPortPPC* port);
void ForbidPPC(struct PrivatePPCBase* PowerPCBase);
void PermitPPC(struct PrivatePPCBase* PowerPCBase);
ULONG Calculator(ULONG value1, ULONG value2, ULONG value3);
ULONG MeasureCPUClock(ULONG tbclock);        /* kernel.c, called by Start() */
VOID FinalCalc(ULONG counter, ULONG tbu, ULONG tbl, ULONG value1, ULONG value2, struct WaitTime* myWait);
STRPTR CopyStr(APTR source, APTR dest);
void PerformPad(struct RDFData* rdfData, ULONG flag, APTR (*putchproc)(APTR, UBYTE), LONG prependNum);
void MakeHex(struct RDFData* rdfData, ULONG flag, LONG value);
void MakeDecimal(struct RDFData* rdfData, BOOL sign, LONG value);
LONG AdjustParam(struct RDFData* rdfData, ULONG flag);
LONG AdjustParamInt(struct RDFData* rdfData);
ULONG getNum(struct RDFData* rdfData);
void FreeAllExcMem(struct PrivatePPCBase* PowerPCBase, struct ExcInfo* myInfo);
void AddExcList(struct PrivatePPCBase* PowerPCBase, struct ExcInfo* excInfo, struct ExcData* newData, ULONG* currExc, ULONG flag);
void LinkExcList(struct PrivatePPCBase* PowerPCBase, struct ExcInfo* excInfo);

#define NOSWITCH __attribute__((section(".text.noswitch")))

static inline ULONG getLeadZ(ULONG value) {
    asm volatile("cntlzw %0, %0":"+r"(value));
    return value;
}

/* Unsigned 32x32 -> 64 bit multiply. GCC emits mullw + mulhwu for this. */
static inline void mulInt64(struct UInt64* myint64, ULONG value1, ULONG value2)
{
    uint64_t result = (uint64_t)value1 * value2;

    myint64->ui_High = (ULONG)(result >> 32);
    myint64->ui_Low  = (ULONG)result;
}

/*
    The three helpers below call code outside the library (handlers, task hooks,
    snoop functions). The clobbers are the SysV volatile set: r0, r3-r12, f0-f13,
    ctr, lr, xer, cr0, cr1, cr5-cr7.
*/
static inline void CallTaskHook(APTR code, ULONG toc)
{
    ULONG saved_r2;

    __asm__ volatile(
        "mr     %[sv], 2            \n\t"   /* save compiler's r2 (SDA/TOC) */
        "mr     2, %[a]             \n\t"   /* param 1 -> r2               */
        "mtctr  %[fn]               \n\t"
        "bctrl                      \n\t"   /* call, lr = return address   */
        "mr     2, %[sv]            \n\t"   /* restore r2                  */
        : [sv] "=&r"(saved_r2)
        : [a]  "r"(toc),
          [fn] "r"(code)
        : "r0", "r3", "r4", "r5", "r6", "r7", "r8", "r9", "r10", "r11", "r12",
          "fr0", "fr1", "fr2", "fr3", "fr4", "fr5", "fr6", "fr7",
          "fr8", "fr9", "fr10", "fr11", "fr12", "fr13",
          "ctr", "lr", "xer",
          "cr0", "cr1", "cr5", "cr6", "cr7",
          "memory");
}

static inline ULONG CallHandler(APTR fn, ULONG arg_r2, APTR arg_r3)
{
    register ULONG r3 __asm__("r3") = (ULONG)arg_r3;
    ULONG saved_r2;

    __asm__ volatile(
        "mr     %[sv], 2            \n\t"   /* save compiler's r2 (SDA/TOC) */
        "mr     2, %[a]             \n\t"   /* param 1 -> r2               */
        "mtctr  %[fn]               \n\t"
        "bctrl                      \n\t"   /* call, lr = return address   */
        "mr     2, %[sv]            \n\t"   /* restore r2                  */
        : [sv] "=&r"(saved_r2),
          "+r"(r3)                          /* param 2 in, result out      */
        : [a]  "r"(arg_r2),
          [fn] "r"(fn)
        : "r0", "r4", "r5", "r6", "r7", "r8", "r9", "r10", "r11", "r12",
          "fr0", "fr1", "fr2", "fr3", "fr4", "fr5", "fr6", "fr7",
          "fr8", "fr9", "fr10", "fr11", "fr12", "fr13",
          "ctr", "lr", "xer",
          "cr0", "cr1", "cr5", "cr6", "cr7",
          "memory");

    return r3;
}

static inline ULONG CallSnoop(APTR fn, ULONG arg_r2, ULONG arg_r3, ULONG arg_r4, ULONG arg_r5, ULONG arg_r6)
{
    register ULONG r3 __asm__("r3") = (ULONG)arg_r3;
    register ULONG r4 __asm__("r4") = (ULONG)arg_r4;
    register ULONG r5 __asm__("r5") = (ULONG)arg_r5;
    register ULONG r6 __asm__("r6") = (ULONG)arg_r6;
    ULONG saved_r2;

    __asm__ volatile(
        "mr     %[sv], 2            \n\t"   /* save compiler's r2 (SDA/TOC) */
        "mr     2, %[a]             \n\t"   /* param 1 -> r2               */
        "mtctr  %[fn]               \n\t"
        "bctrl                      \n\t"   /* call, lr = return address   */
        "mr     2, %[sv]            \n\t"   /* restore r2                  */
        : [sv] "=&r"(saved_r2),
          "+r"(r3)                          /* param 2 in, result out      */
        : [a]  "r"(arg_r2),
          [fn] "r"(fn),
          "r"(r4), "r"(r5), "r"(r6)
        : "r0", "r7", "r8", "r9", "r10", "r11", "r12",
          "fr0", "fr1", "fr2", "fr3", "fr4", "fr5", "fr6", "fr7",
          "fr8", "fr9", "fr10", "fr11", "fr12", "fr13",
          "ctr", "lr", "xer",
          "cr0", "cr1", "cr5", "cr6", "cr7",
          "memory");

    return r3;
}

#define _LVOAllocVec32      -54
#define _LVOFreeVec32       -60
#define _LVOSprintF68K      -66
#define _LVOAllocVec        -684
#define _LVOAllocMem        -198
#define _LVOStricmp         -162
#define _LVOInsertPPC       -402
#define _LVOFindNamePPC     -444
#define _LVOSystemStart     -870
#define _LVOStartTask       -876
#define _LVOEndTask         -882

#undef TASKPPCB_ATOMIC      //TasksPPC.h is wrong. See TasksPPC.i
#undef TASKPPCF_ATOMIC
#define TASKPPCB_EMULATOR   4
#define TASKPPCB_ATOMIC     5
#define TASKPPCB_ASYNC68K   12      //Q1: an async Run68K is out, WaitFor68K collects it
#define TASKPPCB_DELETED    13      //W3: DeleteTaskPPC has torn this task down
#define TASKPPCB_CREATORPPC 14
#define TASKPPCB_CRASHED    15
#define TASKPPCF_EMULATOR   (1L<<4)
#define TASKPPCF_ATOMIC     (1L<<5)
#define TASKPPCF_ASYNC68K   (1L<<12)
#define TASKPPCF_DELETED    (1L<<13)
#define TASKPPCF_CREATORPPC (1L<<14)
#define TASKPPCF_CRASHED    (1L<<15)

#endif /* _SUPPORT_H */
