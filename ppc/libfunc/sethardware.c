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
#include <exec/nodes.h>
#include <exec/lists.h>
#include <powerpc/powerpc.h>
#pragma pack(pop)

#include "../libfunc.h"
#include "../support.h"
#include "../../src/powerpc.h"
#include "../../src/constants.h"

#define DFUNC(x) x

static inline void setIABR(ULONG address)
{
    asm volatile("mtspr 1010, %0"::"r"(address));
}

static inline void setDABR(ULONG address)
{
    asm volatile("mtspr 1013, %0"::"r"(address));
}

/* Clear the FP exception enable and sticky bits before FP exceptions are switched on */
static inline void SetFPExc(void)
{
    asm volatile(
        "mtfsfi 1,0     \n"
        "mtfsfi 2,0     \n"
        "mtfsb0 3       \n"
        "mtfsb0 12      \n"
        "mtfsb0 21      \n"
        "mtfsb0 22      \n"
        "mtfsb0 23      \n"
        ::: "memory");
}

ULONG L_SetHardware(struct PrivatePPCBase* PowerPCBase, ULONG flags, APTR param)
{
    DFUNC(kprintf("[PPC] powerpc.library/SetHardware(%d, %08x)\n", flags, param));

    ULONG status = HW_AVAILABLE;

    if (flags == HW_TRACEON)
    {
        ULONG key = L_Super(PowerPCBase);
        setMSR(getMSR() | MSR_SE);
        L_User(PowerPCBase, key);
    }
    else if (flags == HW_TRACEOFF)
    {
        ULONG key = L_Super(PowerPCBase);
        setMSR(getMSR() & ~MSR_SE);
        L_User(PowerPCBase, key);
    }
    else if (flags == HW_BRANCHTRACEON)
    {
        ULONG key = L_Super(PowerPCBase);
        setMSR(getMSR() | MSR_BE);
        L_User(PowerPCBase, key);
    }
    else if (flags == HW_BRANCHTRACEOFF)
    {
        ULONG key = L_Super(PowerPCBase);
        setMSR(getMSR() & ~MSR_BE);
        L_User(PowerPCBase, key);
    }
    else if (flags == HW_FPEXCON)
    {
        ULONG key = L_Super(PowerPCBase);
        SetFPExc();
        setMSR(getMSR() | MSR_FE0 | MSR_FE1);
        L_User(PowerPCBase, key);
    }
    else if (flags == HW_FPEXCOFF)
    {
        ULONG key = L_Super(PowerPCBase);
        setMSR(getMSR() & ~(MSR_FE0 | MSR_FE1));
        L_User(PowerPCBase, key);
    }
    else if (flags == HW_SETIBREAK)
    {
        ULONG address = ((ULONG)param & -4) | 3;
        ULONG key = L_Super(PowerPCBase);
        setIABR(address);
        L_User(PowerPCBase, key);
    }
    else if (flags == HW_CLEARIBREAK)
    {
        ULONG key = L_Super(PowerPCBase);
        setIABR(0);
        L_User(PowerPCBase, key);
    }
    else if (flags == HW_SETDBREAK)
    {
        ULONG address = ((ULONG)param & -8) | 7;
        ULONG key = L_Super(PowerPCBase);
        setDABR(address);
        L_User(PowerPCBase, key);
    }
    else if (flags == HW_CLEARDBREAK)
    {
        ULONG key = L_Super(PowerPCBase);
        setDABR(0);
        L_User(PowerPCBase, key);
    }
    else if (flags == HW_SETDEBUGMODE)   /* private, used by PowerDebugMode() */
    {
        /* This library has no run-time debug level (DFUNC is compile time): accepted, nothing to store */
    }
    else if (flags == HW_PPCSTATE)       /* private, used by GetPPCState() */
    {
        status = PPCSTATEF_POWERSAVE;
        if (PowerPCBase->pp_WaitingTasks.mlh_Head->mln_Succ)
        {
            status = PPCSTATEF_APPACTIVE;
        }
        if (PowerPCBase->pp_ReadyTasks.mlh_Head->mln_Succ)
        {
            status = PPCSTATEF_APPRUNNING;
        }
    }
    else
    {
        status = HW_NOTAVAILABLE;
    }

    return status;
}
