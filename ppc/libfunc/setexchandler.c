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
#include <exec/memory.h>
#include <exec/lists.h>
#include <powerpc/powerpc.h>
#pragma pack(pop)

#include "../libfunc.h"
#include "../support.h"
#include "../../src/constants.h"

#define DFUNC(x) /* x */

APTR L_SetExcHandler(struct PrivatePPCBase* PowerPCBase, struct TagItem* taglist)
{
    DFUNC(kprintf("[PPC] powerpc.library/SetExcHandler(%08x)\n", taglist));

    struct ExcInfo* excInfo;
    ULONG value;

    if (!(excInfo = AllocVec68K(PowerPCBase, sizeof(struct ExcInfo), MEMF_PUBLIC | MEMF_CLEAR)))
    {
        return NULL;
    }

    if (!(value = L_GetTagDataPPC(PowerPCBase, EXCATTR_CODE, 0, taglist)))
    {
        FreeVec68K(PowerPCBase, excInfo);
        return NULL;
    }

    excInfo->ei_ExcData.ed_Code = (APTR)value;
    value = L_GetTagDataPPC(PowerPCBase, EXCATTR_FLAGS, 0, taglist);

    if (!(value & (EXCF_SMALLCONTEXT | EXCF_LARGECONTEXT)) || !(value & (EXCF_GLOBAL | EXCF_LOCAL)))
    {
        FreeVec68K(PowerPCBase, excInfo);
        return NULL;
    }           

    struct TaskPPC* value2 = (struct TaskPPC*)L_GetTagDataPPC(PowerPCBase, EXCATTR_TASK, 0, taglist);

    if ((value & EXCF_GLOBAL) || ((value & EXCF_LOCAL) && (value2)))
    {
        excInfo->ei_ExcData.ed_Task = value2;
    }
    else
    {
        excInfo->ei_ExcData.ed_Task = PowerPCBase->pp_ThisPPCProc;
    }

    excInfo->ei_ExcData.ed_Flags = value;
    excInfo->ei_ExcData.ed_Data = L_GetTagDataPPC(PowerPCBase, EXCATTR_DATA, 0, taglist);
    excInfo->ei_ExcData.ed_Node.ln_Name = (APTR)L_GetTagDataPPC(PowerPCBase, EXCATTR_NAME, 0, taglist);
    excInfo->ei_ExcData.ed_Node.ln_Pri = (BYTE)L_GetTagDataPPC(PowerPCBase, EXCATTR_PRI, 0, taglist);
    excInfo->ei_ExcData.ed_Node.ln_Type = NT_INTERRUPT;
    excInfo->ei_ExcData.ed_TimeBasePtr = (APTR)L_GetTagDataPPC(PowerPCBase, EXCATTR_TIMEDREMOVAL, 0, taglist);
    value = L_GetTagDataPPC(PowerPCBase, EXCATTR_EXCID, 0, taglist);
    excInfo->ei_ExcData.ed_ExcID = value;

    if (!(value))
    {
        FreeVec68K(PowerPCBase, excInfo);
        return NULL;
    }

    ULONG flag = 0;
    while (1)
    {
        struct ExcData* newData;

        if (value & EXCF_MCHECK)
        {
            if (!(newData = AllocVec68K(PowerPCBase, sizeof(struct ExcData), MEMF_PUBLIC)))
            {
                flag = 1;
                break;
            }
            AddExcList(PowerPCBase, excInfo, newData, (ULONG*)&excInfo->ei_MachineCheck, EXCF_MCHECK);
        }
        if (value & EXCF_DACCESS)
        {
            if (!(newData = AllocVec68K(PowerPCBase, sizeof(struct ExcData), MEMF_PUBLIC)))
            {
                flag = 1;
                break;
            }
            AddExcList(PowerPCBase, excInfo, newData, (ULONG*)&excInfo->ei_DataAccess, EXCF_DACCESS);
        }
        if (value & EXCF_IACCESS)
        {
            if (!(newData = AllocVec68K(PowerPCBase, sizeof(struct ExcData), MEMF_PUBLIC)))
            {
                flag = 1;
                break;
            }
            AddExcList(PowerPCBase, excInfo, newData, (ULONG*)&excInfo->ei_InstructionAccess, EXCF_IACCESS);
        }
        if (value & EXCF_INTERRUPT)
        {
            if (!(newData = AllocVec68K(PowerPCBase, sizeof(struct ExcData), MEMF_PUBLIC)))
            {
                flag = 1;
                break;
            }
            AddExcList(PowerPCBase, excInfo, newData, (ULONG*)&excInfo->ei_Interrupt, EXCF_INTERRUPT);
        }
        if (value & EXCF_ALIGN)
        {
            if (!(newData = AllocVec68K(PowerPCBase, sizeof(struct ExcData), MEMF_PUBLIC)))
            {
                flag = 1;
                break;
            }
            AddExcList(PowerPCBase, excInfo, newData, (ULONG*)&excInfo->ei_Alignment, EXCF_ALIGN);
        }
        if (value & EXCF_PROGRAM)
        {
            if (!(newData = AllocVec68K(PowerPCBase, sizeof(struct ExcData), MEMF_PUBLIC)))
            {
                flag = 1;
                break;
            }
            AddExcList(PowerPCBase, excInfo, newData, (ULONG*)&excInfo->ei_Program, EXCF_PROGRAM);
        }
        if (value & EXCF_FPUN)
        {
            if (!(newData = AllocVec68K(PowerPCBase, sizeof(struct ExcData), MEMF_PUBLIC)))
            {
                flag = 1;
                break;
            }
            AddExcList(PowerPCBase, excInfo, newData, (ULONG*)&excInfo->ei_FPUnavailable, EXCF_FPUN);
        }
        if (value & EXCF_DECREMENTER)
        {
            if (!(newData = AllocVec68K(PowerPCBase, sizeof(struct ExcData), MEMF_PUBLIC)))
            {
                flag = 1;
                break;
            }
            AddExcList(PowerPCBase, excInfo, newData, (ULONG*)&excInfo->ei_Decrementer, EXCF_DECREMENTER);
        }
        if (value & EXCF_SC)
        {
            if (!(newData = AllocVec68K(PowerPCBase, sizeof(struct ExcData), MEMF_PUBLIC)))
            {
                flag = 1;
                break;
            }
            AddExcList(PowerPCBase, excInfo, newData, (ULONG*)&excInfo->ei_SystemCall, EXCF_SC);
        }
        if (value & EXCF_TRACE)
        {
            if (!(newData = AllocVec68K(PowerPCBase, sizeof(struct ExcData), MEMF_PUBLIC)))
            {
                flag = 1;
                break;
            }
            AddExcList(PowerPCBase, excInfo, newData, (ULONG*)&excInfo->ei_Trace, EXCF_TRACE);
        }
        if (value & EXCF_PERFMON)
        {
            if (!(newData = AllocVec68K(PowerPCBase, sizeof(struct ExcData), MEMF_PUBLIC)))
            {
                flag = 1;
                break;
            }
            AddExcList(PowerPCBase, excInfo, newData, (ULONG*)&excInfo->ei_PerfMon, EXCF_PERFMON);
        }
        if (value & EXCF_IABR)
        {
            if (!(newData = AllocVec68K(PowerPCBase, sizeof(struct ExcData), MEMF_PUBLIC)))
            {
                flag = 1;
                break;
            }
            AddExcList(PowerPCBase, excInfo, newData, (ULONG*)&excInfo->ei_IABR, EXCF_IABR);
        }
        break;
    }

    if (flag)
    {
        FreeAllExcMem(PowerPCBase, excInfo);    //E1: nothing is linked yet, so freeing is safe
        FreeVec68K(PowerPCBase, excInfo);
        return NULL;
    }

    LinkExcList(PowerPCBase, excInfo);          //E1: every entry at once, after the last allocation (supportppc.c)

    CauseDECInterrupt(PowerPCBase);

    /*
     * E2: NO ENTRY, NO WAIT. An EXCATTR_EXCID with none of the twelve bits
     * above (EXCF_ALTIVECUNAV alone, or an EXCB_ number used as a mask)
     * makes no entry, so ed_LastExc stays NULL, and the wait read through
     * it: the task was killed, or under NoZeroGuard it spun for ever.
     * MATCHES WarpOS (powerpc.p:11432-11433) and 17.13b
     * (ppcfunctions.p:9041-9042), which skip the wait and return the
     * handle. RemExcHandler below frees such a handle at once.
     */
    if (excInfo->ei_ExcData.ed_LastExc)
    {
        while (!(*(volatile ULONG*)&(excInfo->ei_ExcData.ed_LastExc->ed_Flags) & EXCF_ACTIVE));
    }

    return excInfo;
}
