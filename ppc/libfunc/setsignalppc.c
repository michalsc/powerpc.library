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

ULONG L_SetSignalPPC(struct PrivatePPCBase* PowerPCBase, ULONG signals, ULONG mask)
{
    struct PrivatePPCBase* privPowerPCBase = (struct PrivatePPCBase*)PowerPCBase;

    DFUNC(kprintf("[PPC] powerpc.library/SetSignalPPC(%08x, %08x)\n", signals, mask));

    struct TaskPPC* myTask = privPowerPCBase->pp_ThisPPCProc;
    LockMutexPPC(&privPowerPCBase->pp_Mutex);

    ULONG oldSig = myTask->tp_Task.tc_SigRecvd;
    myTask->tp_Task.tc_SigRecvd = (signals & mask) | (oldSig & ~mask);  //X1: oldSig is RETURNED, so it must not change. "oldSig &= ~mask" returned the old signals with the changed bits cleared, and "SetSignalPPC(0, mask) & mask" -- the usual Ctrl-C poll -- was always 0. WarpOS returns the untouched old value ("andc r7,r31,r5" on a copy, then r31, powerpc.p:10673-10700). REVIEW-LIB.md X1

    FreeMutexPPC(&privPowerPCBase->pp_Mutex);

    CheckExcSignal(privPowerPCBase, myTask, 0);

    return oldSig;
}