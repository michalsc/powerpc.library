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
#include <exec/types.h>
#include <exec/memory.h>
#include <powerpc/portsPPC.h>
#pragma pack(pop)

#include <stdlib.h>
#include <stdarg.h>
#include <stdint.h>

#include "support.h"
#include "libfunc.h"

#include "../src/powerpc.h"
#include "../src/constants.h"

typedef void (*putc_func)(void *data, char c);

char * strcpy(char *s1, const char *s2)
{
    char *s = s1;
    while ((*s++ = *s2++) != 0) {}
    return (s1);
}

int strcmp(const char *s1, const char *s2)
{
    for ( ; *s1 == *s2; s1++, s2++)
    if (*s1 == '\0')
        return 0;
    return ((*(unsigned char *)s1 < *(unsigned char *)s2) ? -1 : +1);
}

__attribute__((optimize("no-tree-loop-distribute-patterns")))
size_t strlen(const char * str)
{
    int len = 0;

    while (*str++) len++;

    return len;
}

static void int_itoa(char *buf, char base, uintptr_t value, char zero_pad, int precision, int size_mod, char big, int alternate_form, int neg, char sign)
{
    int length = 0;

    do {
        char c = value % base;

        if (c >= 10) {
            if (big)
                c += 'A'-10;
            else
                c += 'a'-10;
        }
        else
            c += '0';

        value = value / base;
        buf[length++] = c;
    } while(value != 0);

    if (precision != 0)
    {
        while (length < precision)
            buf[length++] = '0';
    }
    else if (size_mod != 0 && zero_pad)
    {
        int sz_mod = size_mod;
        if (alternate_form)
        {
            if (base == 16) sz_mod -= 2;
            else if (base == 8) sz_mod -= 1;
        }
        if (neg)
            sz_mod -= 1;

        while (length < sz_mod)
            buf[length++] = '0';
    }
    if (alternate_form)
    {
        if (base == 8)
            buf[length++] = '0';
        if (base == 16) {
            buf[length++] = big ? 'X' : 'x';
            buf[length++] = '0';
        }
    }

    if (neg)
        buf[length++] = '-';
    else {
        if (sign == '+')
            buf[length++] = '+';
        else if (sign == ' ')
            buf[length++] = ' ';
    }

    for (int i=0; i < length/2; i++)
    {
        char tmp = buf[i];
        buf[i] = buf[length - i - 1];
        buf[length - i - 1] = tmp;
    }

    buf[length] = 0;
}


#define LOG2_10 3.321928094887362

static double pow10_tab[] = {
    1e00, 1e01, 1e02, 1e03, 1e04, 1e05, 1e06, 1e07, 1e08,
    1e09, 1e10, 1e11, 1e12, 1e13, 1e14, 1e15, 1e16, 1e17,
    1e18, 1e19, 1e20, 1e21, 1e22, 1e23, 1e24, 1e25, 1e26, 
    1e27, 1e28, 1e29, 1e30, 1e31
};

static double pow10_32tab[] = {
    1e00, 1e32, 1e64, 1e96, 1e128, 1e160, 1e192, 1e224, 1e256, 1e288
};

static double pow10_neg32tab[] = {
    1e-00, 1e-32, 1e-64, 1e-96, 1e-128, 1e-160, 1e-192, 1e-224, 1e-256, 1e-288, 1e-320,
};

double my_pow10(int exp)
{
    if (exp >= 0 && exp < 308) {
        return (pow10_tab[exp % 32] * pow10_32tab[exp / 32]);
    } else if (exp >= -323 && exp < 0) {
        return (pow10_neg32tab[-exp/32] / pow10_tab[(-exp) % 32]);
    }
    else return 0;
}

asm(".globl HaltErrorCrash\n"
"HaltErrorCrash: mr 0, 3 \n"
"               .long 0 \n"
);

void __attribute__((noreturn)) HaltErrorCrash(ULONG);

void __attribute__((noreturn)) HaltError(ULONG err)
{
    kprintf("[PPC] Dying on HaltError %08x\n", err);
    HaltErrorCrash(err);
}

int my_log10(double v)
{
    const int maxp = 308;
    const int minp = -323;
    int min = minp;
    int max = maxp; 
    int mid = (max + min) / 2;
    
    do {
        double p = my_pow10(mid);
        
        /* If 10^mid == v then return mid */
        if (v == p) return mid;
        else
        {
            /* If p > v then select lower half */
            if (p > v)
            {
                max = mid;
            }
            /* Otherwise select upper half */
            else
            {
                min = mid;
            }
            mid = (max + min) / 2;
        } 
    } while ((max - min) > 1);

    return mid;
}

static void int_ftoa(char *buf, double value)
{
    int exp = 0;
    char c;

    union {
        uint64_t u64;
        double d;
    } u;

    u.d = value;

    if ((u.u64 & 0x7ff0000000000000ULL) == 0x7ff0000000000000 && (u.u64 & 0x000fffffffffffff) != 0)
    {
        *buf++ = 'N';
        *buf++ = 'a';
        *buf++ = 'N';
        *buf++ = 0;
        return;
    }

    if ((u.u64 & 0x7fffffffffffffffULL) == 0x7ff0000000000000)
    {
        if (u.u64 & 0x8000000000000000)
            *buf++ = '-';
        else
            *buf++ = ' ';
        *buf++ = 'I';
        *buf++ = 'n';
        *buf++ = 'f';
        *buf++ = 0;
        return;
    }

    if (value < 0)
    {
        *buf++ = '-';
        value = -value;
    }

    if (value == 0.0) {
        exp = 0;
        value = 0;
    }
    else
    {
        exp = my_log10(value);
        value /= my_pow10(exp);
    }

    c = (int)value;
    *buf++ = '0' + c;
    *buf++ = '.';

    for(int i=0; i < 5; i++)
    {
        value = (value - c) * 10;
        c = (int)value;
        *buf++ = '0' + c;
    }
    
    *buf++ = 'E';
    if (exp < 0)
    {
        *buf++ = '-';
        exp = -exp;
    }
    int_itoa(buf, 10, exp, 0, 0, 0, 0, 0, 0, 0);
}

void vkprintf_pc(putc_func putc_f, void *putc_data, const char * restrict format, va_list args)
{
    char tmpbuf[32];
    char c;

    do
    {
        char alternate_form = 0;
        int size_mod = 0;
        int length_mod = 0;
        int precision = 0;
        char zero_pad = 0;
        char *str;
        char sign = 0;
        char leftalign = 0;
        uintptr_t value = 0;
        intptr_t ivalue = 0;

        char big = 0;

        c = *format++;

        if (c != '%')
        {
            putc_f(putc_data, c);
        }
        else
        {
            c = *format++;

            if (c == '#') {
                alternate_form = 1;
                c = *format++;
            }

            if (c == '-') {
                leftalign = 1;
                c = *format++;
            }

            if (c == ' ' || c == '+') {
                sign = c;
                c = *format++;
            }

            if (c == '0') {
                zero_pad = 1;
                c = *format++;
            }

            while(c >= '0' && c <= '9') {
                size_mod = size_mod * 10;
                size_mod = size_mod + c - '0';
                c = *format++;
            }

            if (c == '.') {
                c = *format++;
                while(c >= '0' && c <= '9') {
                    precision = precision * 10;
                    precision = precision + c - '0';
                    c = *format++;
                }
            }

            big = 0;

            if (c == 'h')
            {
                c = *format++;
                if (c == 'h')
                {
                    c = *format++;
                    length_mod = 1;
                }
                else length_mod = 2;
            }
            else if (c == 'l')
            {
                c = *format++;
                if (c == 'l')
                {
                    c = *format++;
                }
                length_mod = 8;
            }
            else if (c == 'j')
            {
                c = *format++;
                length_mod = 9;
            }
            else if (c == 't')
            {
                c = *format++;
                length_mod = 10;
            }
            else if (c == 'z')
            {
                c = *format++;
                length_mod = 11;
            }

            switch (c) {
                case 0:
                    return;

                case '%':
                    putc_f(putc_data, '%');
                    break;

                case 'f':
                    int_ftoa(tmpbuf, va_arg(args, double));
                    str = tmpbuf;
                    size_mod -= strlen(str);
                    while (*str) {
                        putc_f(putc_data, *str++);
                    }
                    break;

                case 'p':
                    value = va_arg(args, uintptr_t);
                    int_itoa(tmpbuf, 16, value, 1, 2*sizeof(uintptr_t), 2*sizeof(uintptr_t), big, 1, 0, sign);
                    str = tmpbuf;
                    size_mod -= strlen(str);
                    while (*str) {
                        putc_f(putc_data, *str++);
                    }
                    break;

                case 'X':
                    big = 1;
                    /* fallthrough */
                case 'x':
                    switch (length_mod) {
                        case 8:
                            value = va_arg(args, uint64_t);
                            break;
                        case 9:
                            value = va_arg(args, uintmax_t);
                            break;
                        case 10:
                            value = va_arg(args, uintptr_t);
                            break;
                        case 11:
                            value = va_arg(args, size_t);
                            break;
                        default:
                            value = va_arg(args, unsigned int);
                            break;
                    }
                    int_itoa(tmpbuf, 16, value, zero_pad, precision, size_mod, big, alternate_form, 0, sign);
                    str = tmpbuf;
                    size_mod -= strlen(str);
                    if (!leftalign)
                        while(size_mod-- > 0)
                            putc_f(putc_data, ' ');
                    while(*str) {
                        putc_f(putc_data, *str++);
                    }
                    if (leftalign)
                        while(size_mod-- > 0)
                            putc_f(putc_data, ' ');
                    break;

                case 'u':
                    switch (length_mod) {
                        case 8:
                            value = va_arg(args, uint64_t);
                            break;
                        case 9:
                            value = va_arg(args, uintmax_t);
                            break;
                        case 10:
                            value = va_arg(args, uintptr_t);
                            break;
                        case 11:
                            value = va_arg(args, size_t);
                            break;
                        default:
                            value = va_arg(args, unsigned int);
                            break;
                    }
                    int_itoa(tmpbuf, 10, value, zero_pad, precision, size_mod, 0, alternate_form, 0, sign);
                    str = tmpbuf;
                    size_mod -= strlen(str);
                    if (!leftalign)
                        while(size_mod-- > 0)
                            putc_f(putc_data, ' ');
                    while(*str) {
                        putc_f(putc_data, *str++);
                    }
                    if (leftalign)
                        while(size_mod-- > 0)
                            putc_f(putc_data, ' ');
                    break;

                case 'd':
                case 'i':
                    switch (length_mod) {
                        case 8:
                            ivalue = va_arg(args, int64_t);
                            break;
                        case 9:
                            ivalue = va_arg(args, intmax_t);
                            break;
                        case 10:
                            ivalue = va_arg(args, intptr_t);
                            break;
                        case 11:
                            ivalue = va_arg(args, size_t);
                            break;
                        default:
                            ivalue = va_arg(args, int);
                            break;
                    }
                    if (ivalue < 0)
                        int_itoa(tmpbuf, 10, -ivalue, zero_pad, precision, size_mod, 0, alternate_form, 1, sign);
                    else
                        int_itoa(tmpbuf, 10, ivalue, zero_pad, precision, size_mod, 0, alternate_form, 0, sign);
                    str = tmpbuf;
                    size_mod -= strlen(str);
                    if (!leftalign)
                        while(size_mod-- > 0)
                            putc_f(putc_data, ' ');
                    while(*str) {
                        putc_f(putc_data, *str++);
                    }
                    if (leftalign)
                        while(size_mod-- > 0)
                            putc_f(putc_data, ' ');
                    break;

                case 'o':
                    switch (length_mod) {
                        case 8:
                            value = va_arg(args, uint64_t);
                            break;
                        case 9:
                            value = va_arg(args, uintmax_t);
                            break;
                        case 10:
                            value = va_arg(args, uintptr_t);
                            break;
                        case 11:
                            value = va_arg(args, size_t);
                            break;
                        default:
                            value = va_arg(args, uint32_t);
                            break;
                    }
                    int_itoa(tmpbuf, 8, value, zero_pad, precision, size_mod, 0, alternate_form, 0, sign);
                    str = tmpbuf;
                    size_mod -= strlen(str);
                    if (!leftalign)
                        while(size_mod-- > 0)
                            putc_f(putc_data, ' ');
                    while(*str) {
                        putc_f(putc_data, *str++);
                    }
                    if (leftalign)
                        while(size_mod-- > 0)
                            putc_f(putc_data, ' ');
                    break;

                case 'c':
                    putc_f(putc_data, va_arg(args, int));
                    break;

                case 's':
                    {
                        str = va_arg(args, char *);
                        do {
                            if (*str == 0)
                                break;
                            else
                                putc_f(putc_data, *str);
                            size_mod--;
                        } while(*str++ && --precision);
                        while (size_mod-- > 0)
                            putc_f(putc_data, ' ');
                    }
                    break;

                default:
                    putc_f(putc_data, c);
                    break;
            }
        }
    } while(c != 0);
}

struct PutCharData {
    int position;
    char buffer[256];
};

void putByte(void *vdata, char c)
{
    struct PutCharData *data = (struct PutCharData*)vdata;
    data->buffer[data->position++] = c;
    /* a full buffer is handed over one byte early and terminated: Emu68 prints up to the NUL */
    if (c == 0 || data->position == sizeof(data->buffer) - 1) {
        data->buffer[data->position] = 0;
        *(char**)0xbfff04 = data->buffer;
        data->position = 0;
    }
}

void kprintf(const char * format, ...)
{
    struct PutCharData data;
    data.position = 0;
    va_list v;
    va_start(v, format);
    vkprintf_pc(putByte, &data, format, v);
    va_end(v);
}

void CauseDECInterrupt(struct PrivatePPCBase* PowerPCBase)
{
    if (!(PowerPCBase->pp_ExceptionMode))
    {
        ULONG key = L_Super(PowerPCBase);
        PowerPCBase->pp_ExceptionMode = -1;
        setDEC(30);
        L_User(PowerPCBase, key);
        while (PowerPCBase->pp_ExceptionMode);
    }

    return;
}

APTR AllocVec68K(struct PrivatePPCBase* PowerPCBase, ULONG size, ULONG flags)
{
    APTR memBlock = NULL;

    if (size)
    {
        flags = (flags & ~MEMF_CHIP);
        memBlock = (APTR)L_Run68KLowLevel(PowerPCBase, (ULONG)PowerPCBase, _LVOAllocVec32, 0, 0, size, flags);
    }
    return memBlock;
}

void FreeVec68K(struct PrivatePPCBase* PowerPCBase, APTR memBlock)
{
    if (memBlock) {
        L_Run68KLowLevel(PowerPCBase, (ULONG)PowerPCBase, _LVOFreeVec32, 0, (ULONG)memBlock, 0, 0);
    }
}

ULONG CheckExcSignal(struct PrivatePPCBase* PowerPCBase, struct TaskPPC* myTask, ULONG signal)
{
    struct PrivatePPCBase* privPowerPCBase = (struct PrivatePPCBase*)PowerPCBase;

    ULONG sigmask;

    LockMutexPPC(&privPowerPCBase->pp_Mutex);

    sigmask = (myTask->tp_Task.tc_SigRecvd | signal) & myTask->tp_Task.tc_SigExcept;

    if (!(sigmask))
    {
        FreeMutexPPC(&PowerPCBase->pp_Mutex);
        return signal;
    }

    myTask->tp_Task.tc_SigRecvd |= sigmask;
    signal = signal & ~sigmask;
    PowerPCBase->pp_TaskExcept = myTask;
    FreeMutexPPC(&PowerPCBase->pp_Mutex);
    CauseDECInterrupt(PowerPCBase);

    /*
        * THE WAIT READS THE FIELD EVERY TIME -- T5 (REVIEW-LIB.md). This was
        * "while (test = (volatile ULONG)PowerPCBase->pp_TaskExcept);": the cast
        * made the VALUE volatile, not the access, and the compiled loop spun on a
        * register. When CauseDECInterrupt returned before the kernel's TaskCheck
        * had cleared the field -- a spurious external interrupt, or a trace or
        * perfmon exit, ends its wait -- the caller spun for ever. Now it waits
        * until TaskCheck runs, at the latest on the next scheduler tick. WarpOS
        * and 17.13b load the field on every turn (CheckExcSignals .check,
        * powerpc.p:3141-3144; .IntWait2, ppcfunctions.p:6237-6239): THIS MATCHES.
        */
    while (*((volatile ULONG*)&PowerPCBase->pp_TaskExcept));

    return signal;
}

void KillTask(struct PrivatePPCBase* PowerPCBase, struct MsgFrame* myFrame)
{
    FreeMsgFramePPC(PowerPCBase, myFrame);

    L_ObtainSemaphorePPC(PowerPCBase, (struct SignalSemaphorePPC*)&PowerPCBase->pp_SemSnoopList);

    struct SnoopData* currSnoop = (struct SnoopData*)PowerPCBase->pp_Snoop.mlh_Head;
    struct SnoopData* nextSnoop;

    struct TaskPPC* PPCtask = PowerPCBase->pp_ThisPPCProc;

    while ((nextSnoop = (struct SnoopData*)currSnoop->sd_Node.ln_Succ))
    {
        if (currSnoop->sd_Type == SNOOP_EXIT)
        {
            CallSnoop(currSnoop->sd_Code, currSnoop->sd_Data, (ULONG)PPCtask, 0, 0, 0);
        }
        currSnoop = nextSnoop;
    }

    L_ReleaseSemaphorePPC(PowerPCBase, (struct SignalSemaphorePPC*)&PowerPCBase->pp_SemSnoopList);

    L_ObtainSemaphorePPC(PowerPCBase, (struct SignalSemaphorePPC*)&PowerPCBase->pp_SemTaskList);

    if (PPCtask->tp_TaskPtr)
    {
        L_RemovePPC(PowerPCBase, (struct Node*)PPCtask->tp_TaskPtr);
    }

    PowerPCBase->pp_NumAllTasks -= 1;

    L_ReleaseSemaphorePPC(PowerPCBase, (struct SignalSemaphorePPC*)&PowerPCBase->pp_SemTaskList);

    PPCtask->tp_Task.tc_State = TS_REMOVED;
    PowerPCBase->pp_FlagReschedule = -1;
    CauseDECInterrupt(PowerPCBase);
    TaskHalt();
}

APTR AllocatePPC(struct PrivatePPCBase*, struct MemHeader* memHeader, ULONG byteSize, ULONG flags)
{
    struct MemChunk* currChunk = NULL;

    if (byteSize)
    {
        byteSize = (byteSize + 31) & -32;

        if (byteSize <= memHeader->mh_Free)
        {
            struct MemChunk* newChunk;
            struct MemChunk* prevChunk = (struct MemChunk*)&memHeader->mh_First;

            while ((currChunk = prevChunk->mc_Next) != NULL)
            {
                if (currChunk->mc_Bytes == byteSize)
                {
                    prevChunk->mc_Next = currChunk->mc_Next;
                    break;
                }
                else if (currChunk->mc_Bytes > byteSize)
                {
                    newChunk = (struct MemChunk*)((ULONG)currChunk + byteSize);
                    newChunk->mc_Next = currChunk->mc_Next;
                    newChunk->mc_Bytes = currChunk->mc_Bytes - byteSize;
                    prevChunk->mc_Next = newChunk;
                    break;
                }
                prevChunk = currChunk;
            }

            if (currChunk)
            {
                memHeader->mh_Free -= byteSize;

                /*
                    CLEARED ONLY WHEN THE POOL HAS MEMF_CLEAR, as WarpOS and exec's
                    AllocPooled do; every block was cleared byte by byte before,
                    which a C library's malloc pool (no MEMF_CLEAR) paid for on every
                    allocation. From Dennis van der Boon's powerpc.library, 346c78a.
                    Word stores: byteSize is a multiple of 32, the chunk is aligned
                    as its puddle.
                */
                if (flags & MEMF_CLEAR)
                {
                    ULONG* buffer = (ULONG*)currChunk;

                    for (ULONG i = 0; i < byteSize / 4; i++)
                    {
                        buffer[i] = 0;
                    }
                }
            }
        }
    }

    return (APTR)currChunk;
}

/********************************************************************************************
*
*        ULONG = DeallocatePPC(struct Library*, struct MemHeader*, APTR, ULONG)
*
*        0, or ERR_EMEM for a block that is free already, in whole or in part. The free list is
*        unchanged then.
*
*********************************************************************************************/

ULONG DeallocatePPC(struct PrivatePPCBase*, struct MemHeader* memHeader, APTR memoryBlock, ULONG byteSize)
{
    if (byteSize)
    {
        ULONG testSize = (((ULONG)memoryBlock) - ((ULONG)(memoryBlock) & -32));
        struct MemChunk* testChunk = (struct MemChunk*)((ULONG)(memoryBlock) & -32);
        ULONG freeSize = testSize + byteSize + 31;

        if (freeSize &= -32)
        {
            /*
                * F7: THE FREED BLOCK JOINS THE FREE CHUNK BELOW IT WHEREVER IT
                * LIES. The walk stops at the last free chunk below the block; a
                * chunk at the block itself is a double free, one reaching into
                * it an overlap, and one ending at it is joined. As 17.13b
                * (ppcfunctions.p:7123-7153). Before, that test ran only when a
                * free chunk lay above the block: one freed above the last free
                * chunk was linked with no join and no overlap test. testChunk
                * is the 32-aligned start (above), which a second declaration
                * here used to hide.
                */
            struct MemChunk* currChunk = (struct MemChunk*)&memHeader->mh_First;

            while ((currChunk->mc_Next) && (currChunk->mc_Next < testChunk))
            {
                currChunk = currChunk->mc_Next;
            }
            /*
                THE CALLER STOPS THE TASK, NOT THIS FUNCTION. HaltError here ran with
                pp_SemMemory held (FreePooledPPC): the task was removed as its owner and
                every later pool call waited for ever. All tests come before the first
                write, so the list is whole when the caller releases the semaphore; the
                one for a free chunk above the block came after the block was linked.
                From Dennis van der Boon's powerpc.library, 69ee4e0.
            */
            if ((currChunk->mc_Next) && ((ULONG)currChunk->mc_Next < (ULONG)testChunk + freeSize))
            {
                return ERR_EMEM;
            }

            if ((currChunk != (struct MemChunk*)&memHeader->mh_First) && ((ULONG)testChunk <= currChunk->mc_Bytes + (ULONG)currChunk))
            {
                if ((ULONG)testChunk < currChunk->mc_Bytes + (ULONG)currChunk)
                {
                    return ERR_EMEM;
                }
                currChunk->mc_Bytes += freeSize;
                testChunk = currChunk;
            }
            else
            {
                testChunk->mc_Next = currChunk->mc_Next;
                currChunk->mc_Next = testChunk;
                testChunk->mc_Bytes = freeSize;
            }

            struct MemChunk* nextChunk = testChunk->mc_Next;

            if (nextChunk)
            {
                if ((ULONG)nextChunk == (ULONG)(testChunk) + testChunk->mc_Bytes)
                {
                    testChunk->mc_Next = nextChunk->mc_Next;
                    testChunk->mc_Bytes = nextChunk->mc_Bytes + testChunk->mc_Bytes;
                }
            }
            memHeader->mh_Free += freeSize;
        }
    }
    return 0;
}

void ForbidPPC(struct PrivatePPCBase* PowerPCBase)
{
    PowerPCBase->pp_FlagForbid = 1;
}

void PermitPPC(struct PrivatePPCBase* PowerPCBase)
{
    PowerPCBase->pp_FlagForbid = 0;
}

void MergeIntMsgs(struct PrivatePPCBase* PowerPCBase, struct MsgPortPPC* port)
{
    struct List* intList = &port->mp_IntMsg;

    if (intList->lh_TailPred == (struct Node*)intList)
    {
        return;
    }

    while (1)
    {
        ForbidPPC(PowerPCBase);
        if (!(*((volatile UBYTE*)&PowerPCBase->pp_FlagPortInUse)))
        {
            PowerPCBase->pp_CurrentPort   = port;
            PowerPCBase->pp_FlagPortInUse = -1;
            PermitPPC(PowerPCBase);
            break;
        }
        PermitPPC(PowerPCBase);
        while (*((volatile UBYTE*)&PowerPCBase->pp_FlagPortInUse));
    }

    CauseDECInterrupt(PowerPCBase);

    while (*((volatile UBYTE*)&PowerPCBase->pp_FlagPortInUse));
}

static void __attribute__((noreturn, used)) __calculator_stub()
{
asm("   .globl Calculator       \n"
"Calculator:                    \n"
"       mfctr   %r8             \n"
"       li      %r9,32          \n"
"       mtctr   %r9             \n"
"       li      %r6,0           \n"
"       mr.     %r3,%r3         \n"
"                               \n"
".DoCalcLoop:                   \n"
"        bge-    .XNotNeg       \n"
"                               \n"
"        addc    %r4,%r4,%r4    \n"
"        adde    %r3,%r3,%r3    \n"
"        add     %r6,%r6,%r6    \n"
"        b       .XWasNeg       \n"
"                               \n" 
".XNotNeg:                      \n"
"        addc    %r4,%r4,%r4    \n"
"        adde    %r3,%r3,%r3    \n"
"        add     %r6,%r6,%r6    \n"
"        cmplw   %r5,%r3        \n"
"        bgt-    .SkipNext      \n"
"                               \n" 
".XWasNeg:                      \n"
"        sub.    %r3,%r3,%r5    \n"
"        addi    %r6,%r6,1      \n"
".SkipNext:                     \n"
"        bdnz+   .DoCalcLoop    \n"
"                               \n"
"        mtctr   %r8            \n"
"        mr	     %r3,%r6        \n"
"                               \n"
"        blr                    \n"
);
    __builtin_unreachable();
}

static void __attribute__((noreturn, used)) __finalcalc_stub()
{
asm("   .globl FinalCalc                        \n"
"FinalCalc:                                     \n"
"       mfctr   %%r9                            \n"
"       mtctr   %%r3                            \n"
"       mr.     %%r3,%%r3                       \n"
"       beq-    .TimeCalced                     \n"
"                                               \n"
".CalcLoop:                                     \n"
"       addc    %%r5,%%r5,%%r6                  \n"
"       addze   %%r4,%%r4                       \n"
"       bdnz+   .CalcLoop                       \n"
"                                               \n"
".TimeCalced:                                   \n"
"       addc    %%r5,%%r5,%%r7                  \n"
"       addze   %%r4,%%r4                       \n"
"                                               \n"
"       stw     %%r4,%[WAITTIME_UPPER](%%r8)    \n"
"       stw     %%r5,%[WAITTIME_LOWER](%%r8)    \n"
"       mtctr   %%r9                            \n"
"       blr                                     \n"
:
:[WAITTIME_UPPER]"i"(__builtin_offsetof(struct WaitTime, wt_TimeUpper)),
 [WAITTIME_LOWER]"i"(__builtin_offsetof(struct WaitTime, wt_TimeLower))
);
    __builtin_unreachable();
}

STRPTR CopyStr(APTR source, APTR dest)
{
    ULONG offset = -1;

    UBYTE* mySource = (UBYTE*)source;
    UBYTE* myDest   = (UBYTE*)dest;

    do
    {
        offset ++;
        myDest[offset] = mySource[offset];
    } while (mySource[offset]);

    offset ++;

    return &myDest[offset];
}


ULONG getNum(struct RDFData* rdfData)
{
    ULONG result = 0;

    while (1)
    {
        UBYTE myChar = rdfData->rd_FormatString[0];
        rdfData->rd_FormatString += 1;
        if ((myChar >= '0') && (myChar <= '9'))
        {
            result = result * 10;
            myChar -= '0';
            result = result + myChar;
        }
        else
        {
            rdfData->rd_FormatString -= 1;
            break;
        }
    }
    return result;
}

/********************************************************************************************/

LONG AdjustParamInt(struct RDFData* rdfData)
{
    ULONG* mem = (ULONG*)rdfData->rd_DataStream;
    LONG value = mem[0];
    mem = (ULONG*)((ULONG)mem + 4);
    rdfData->rd_DataStream = (APTR)mem;
    return value;
}

/********************************************************************************************/

LONG AdjustParam(struct RDFData* rdfData, ULONG flag)
{
    if (flag & RDFF_LONG)
    {
        return(AdjustParamInt(rdfData));
    }
    else
    {
        WORD value;
        UWORD* mem = (UWORD*)rdfData->rd_DataStream;
        value = mem[0];
        mem = (UWORD*)((ULONG)mem + 2);
        rdfData->rd_DataStream = (APTR)mem;
        return (LONG)value;
    }
}

/********************************************************************************************/

static const ULONG _DecTable[] = {
    0x3b9aca00, 0x05f5e100, 0x00989680, 0x000f4240, 0x000186a0,
    0x00002710, 0x000003e8, 0x00000064, 0x0000000a, 0x00000000
};

void MakeDecimal(struct RDFData* rdfData, BOOL sign, LONG value)
{
    if ((sign) && (value < 0))
    {
        rdfData->rd_BufPointer[0] = '-';
        rdfData->rd_BufPointer += 1;
        value = -value;
    }
    const ULONG* myTable = _DecTable;
    ULONG tableValue, number;
    ULONG cmpnumber = '0';
    {
        while ((tableValue = myTable[0]) != 0)
        {
            number = '0';
            while (tableValue <= (ULONG)value)
            {
               value -= tableValue;
               number += 1;
            }
            if (number != cmpnumber)
            {
               cmpnumber = 0;
               rdfData->rd_BufPointer[0] = (UBYTE)number;
               rdfData->rd_BufPointer += 1;
            }
            myTable += 1;
        }
    }
    rdfData->rd_BufPointer[0] = (UBYTE)(value + '0');
    rdfData->rd_BufPointer += 1;
    return;
}

/********************************************************************************************/

void MakeHex(struct RDFData* rdfData, ULONG flag, LONG value)
{
    ULONG iterations, currNibble;
    ULONG mySwitch = 0;

    if (value)
    {
        if (flag & RDFF_LONG)
        {
            iterations = 8;
        }
        else
        {
            iterations = 4;
            value = roll(value, 16);
        }
        /*
         * F2: THE VALUE ROTATES IN PLACE, a digit per turn, from the top.
         * The loop took roll(value, 4) without keeping it, so every digit was
         * the first one ("%lx" of 0x12345678 printed "11111111"), and roll()
         * itself rotated by 4 whatever it was given (Internalsppc.h). MATCHES
         * WarpOS's BinToHex, "rotlwi r21,r21,16" for a word, then
         * "rotlwi r21,r21,4" per digit (powerpc.p:14522-14552), and 17.13b
         * (ppcfunctions.p:9851-9885).
         */
        for (ULONG i = 0; i < iterations; i++)
        {
            value = roll(value, 4);
            currNibble = value & 0xf;
            if ((currNibble) || (mySwitch))
            {
                mySwitch = -1;
                if (currNibble > 9)
                {
                    currNibble += 55;
                }
                else
                {
                    currNibble += 48;
                }

                rdfData->rd_BufPointer[0] = currNibble;
                rdfData->rd_BufPointer += 1;
            }
        }
        return;
    }
    rdfData->rd_BufPointer[0] = (UBYTE)(value + '0');
    rdfData->rd_BufPointer += 1;
    return;
}

/********************************************************************************************/

void PerformPad(struct RDFData* rdfData, ULONG flag, APTR (*putchproc)(APTR, UBYTE), LONG prependNum)
{
    UBYTE currChar;
    UBYTE useChar;

    if (flag & RDFF_PREPEND)
    {
        currChar = rdfData->rd_BufPointer[0];
        if (currChar == '-')
        {
            rdfData->rd_BufPointer += 1;
            rdfData->rd_TruncateNum -= 1;
            if (putchproc)
            {
                rdfData->rd_PutChData = putchproc(rdfData->rd_PutChData, currChar);
            }
            else
            {
                STRPTR myData = (STRPTR)rdfData->rd_PutChData;
                myData[0] = currChar;
                rdfData->rd_PutChData = (APTR)((ULONG)rdfData->rd_PutChData + 1);
            }
         }
        useChar = '0';
    }
    else
    {
        useChar = ' ';
    }
    if (prependNum)
    {
        for (int i = 0; i < prependNum; i++)
        {
            if (putchproc)
            {
                rdfData->rd_PutChData  = putchproc(rdfData->rd_PutChData, useChar);
            }
            else
            {
                STRPTR myData = (STRPTR)rdfData->rd_PutChData;
                myData[0] = useChar;
                rdfData->rd_PutChData = (APTR)((ULONG)rdfData->rd_PutChData + 1);
            }
        }
    }
    return;
}

void FreeAllExcMem(struct PrivatePPCBase* PowerPCBase, struct ExcInfo* myInfo)
{
    /* No need to test NULL pointers, FreeVec68K does it */
    FreeVec68K(PowerPCBase, myInfo->ei_MachineCheck);
    FreeVec68K(PowerPCBase, myInfo->ei_DataAccess);
    FreeVec68K(PowerPCBase, myInfo->ei_InstructionAccess);
    FreeVec68K(PowerPCBase, myInfo->ei_Alignment);
    FreeVec68K(PowerPCBase, myInfo->ei_Program);
    FreeVec68K(PowerPCBase, myInfo->ei_FPUnavailable);
    FreeVec68K(PowerPCBase, myInfo->ei_Decrementer);
    FreeVec68K(PowerPCBase, myInfo->ei_SystemCall);
    FreeVec68K(PowerPCBase, myInfo->ei_Trace);
    FreeVec68K(PowerPCBase, myInfo->ei_PerfMon);
    FreeVec68K(PowerPCBase, myInfo->ei_IABR);
    FreeVec68K(PowerPCBase, myInfo->ei_Interrupt);
}

void AddExcList(struct PrivatePPCBase* PowerPCBase, struct ExcInfo* excInfo, struct ExcData* newData, ULONG* currExc, ULONG flag)
{
    /*
     * FILLS THE ENTRY AND RECORDS IT IN excInfo; LinkExcList below links it
     * (E1, REVIEW-LIB.md). This added each entry to pp_ReadyExc at once.
     * SetExcHandler's next AllocVec68K is a 68k round trip, so meanwhile the
     * kernel's decrementer arm could move the entry onto a live list
     * (kernel.c:338-362). If a later allocation failed, FreeAllExcMem freed
     * it still linked, and the next exception of its type called its
     * handler through freed memory. 17.15 has it (src_175/supportppc.c:781-788).
     */
    L_CopyMemPPC(PowerPCBase, (APTR)excInfo, (APTR)newData, sizeof(struct ExcData));
    currExc[0] = (ULONG)newData;
    newData->ed_ExcID = flag;
    excInfo->ei_ExcData.ed_LastExc = newData;
}

void LinkExcList(struct PrivatePPCBase* PowerPCBase, struct ExcInfo* excInfo)
{
    /*
     * EVERY ENTRY AT ONCE, AFTER THE LAST ALLOCATION (E1): one pp_Mutex
     * section adds each entry AddExcList recorded to pp_ReadyExc, in
     * SetExcHandler's allocation order, so pp_ReadyExc ends as it did.
     * MATCHES WarpOS, which links only after every allocation succeeded,
     * under FORBID (powerpc.p:11424-11428, InsExcHandler :2300), and
     * 17.13b's .MakeLists under its atomic lock (ppcfunctions.p:9021-9035,
     * :9077), onto the same pending list.
     */
    struct Node* entry[12];

    entry[0]  = excInfo->ei_MachineCheck;
    entry[1]  = excInfo->ei_DataAccess;
    entry[2]  = excInfo->ei_InstructionAccess;
    entry[3]  = excInfo->ei_Interrupt;
    entry[4]  = excInfo->ei_Alignment;
    entry[5]  = excInfo->ei_Program;
    entry[6]  = excInfo->ei_FPUnavailable;
    entry[7]  = excInfo->ei_Decrementer;
    entry[8]  = excInfo->ei_SystemCall;
    entry[9]  = excInfo->ei_Trace;
    entry[10] = excInfo->ei_PerfMon;
    entry[11] = excInfo->ei_IABR;

    LockMutexPPC(&PowerPCBase->pp_Mutex);
    for (int i = 0; i < 12; i++)
    {
        if (entry[i])
        {
            L_AddHeadPPC(PowerPCBase, (struct List*)&PowerPCBase->pp_ReadyExc, entry[i]);
        }
    }
    FreeMutexPPC(&PowerPCBase->pp_Mutex);
}
