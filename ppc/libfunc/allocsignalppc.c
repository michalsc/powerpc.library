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

#include "../support.h"
#include "../../src/powerpc.h"

#define DFUNC(x) x

LONG L_AllocSignalPPC(struct PPCBase *PowerPCBase, LONG signum)
{
    struct PrivatePPCBase* privPowerPCBase = (struct PrivatePPCBase*)PowerPCBase;
    DFUNC(kprintf("[PPC] powerpc.library/AllocSignalPPC(%08x)\n", signum));

    LONG resAlloc, testAlloc;

    ULONG myAlloc = privPowerPCBase->pp_ThisPPCProc->tp_Task.tc_SigAlloc;

    if (!((BYTE)signum == -1))
    {
        ULONG testAlloc = 1 << signum;
        resAlloc = signum;
        if (testAlloc & myAlloc)
        {
            resAlloc = -1;
        }
    }
    else
    {
        resAlloc = 0x1f;
        do
        {
            testAlloc = 1 << resAlloc;
            if (!(testAlloc & myAlloc))
            {
                break;
            }
        resAlloc--;
        } while(resAlloc > -1);
    }

    if (resAlloc > -1)
    {
        privPowerPCBase->pp_ThisPPCProc->tp_Task.tc_SigAlloc |= 1 << resAlloc;

        LockMutexPPC(&privPowerPCBase->pp_Mutex);
        privPowerPCBase->pp_ThisPPCProc->tp_Task.tc_SigRecvd &= ~(1 << resAlloc);
        privPowerPCBase->pp_ThisPPCProc->tp_Task.tc_SigWait &= ~(1 << resAlloc);
        FreeMutexPPC(&privPowerPCBase->pp_Mutex);
    }

    return resAlloc;
}
