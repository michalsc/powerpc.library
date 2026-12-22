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
#include <exec/memory.h>
#include <powerpc/powerpc.h>
#include <powerpc/tasksPPC.h>
#pragma pack(pop)

#include "../libfunc.h"
#include "../support.h"
#include "../../src/powerpc.h"
#include "../../src/constants.h"

/*
    ChangeStackSwap(oldUpper, newUpper)

    Moves the live part of the stack, from r1 up to oldUpper, to the same distance
    below newUpper, switches r1 to the copy and relocates the back chain. Copy and
    switch are one routine, so no C frame changes between them. The chain ends at
    a zero word (the kernel clears the top frame's back chain when it creates a
    task); a link outside the old live range also ends the walk. Pointers to stack
    objects held elsewhere (in registers or in the frames' contents) are not
    relocated, as in WarpOS: ChangeStack belongs at the start of a program.
*/
ULONG ChangeStackSwap(ULONG oldUpper, ULONG newUpper);

asm(
"   .text                           \n"
"   .align  2                       \n"
"ChangeStackSwap:                   \n"
"   mr      10,1                    \n"    /* r10 = old r1 */
"   sub     5,3,1                   \n"    /* r5  = live size */
"   sub     6,4,5                   \n"    /* r6  = new r1 */
"   srwi.   7,5,2                   \n"
"   beq-    2f                      \n"
"   mtctr   7                       \n"
"   addi    8,1,-4                  \n"
"   addi    9,6,-4                  \n"
"1: lwzu    0,4(8)                  \n"
"   stwu    0,4(9)                  \n"
"   bdnz+   1b                      \n"
"2: sub     7,4,3                   \n"    /* r7  = relocation delta */
"   mr      1,6                     \n"
"   mr      8,6                     \n"
"3: lwz     0,0(8)                  \n"    /* back chain of this frame */
"   cmplw   0,10                    \n"
"   blt-    4f                      \n"    /* below the old live range: end */
"   cmplw   0,3                     \n"
"   bge-    4f                      \n"    /* at or above the old top (or 0): end */
"   add     0,0,7                   \n"
"   stw     0,0(8)                  \n"
"   mr      8,0                     \n"
"   b       3b                      \n"
"4: blr                             \n"
);

LONG L_ChangeStack(struct PrivatePPCBase* PowerPCBase, ULONG NewStackSize)
{
    DFUNC(kprintf("[PPC] powerpc.library/ChangeStack(%d)\n", NewStackSize));

    struct TaskPPC* myTask = PowerPCBase->pp_ThisPPCProc;
    APTR newStack;
    struct MemList* stackMem;

    /* big enough already: nothing changes, the call succeeds (WarpOS returns non-zero too) */
    if (NewStackSize <= myTask->tp_StackSize)
    {
        return CHSTACK_SUCCESS;
    }

    /* only a task running on its own stack can be moved */
    ULONG sp;
    asm volatile("mr %0,1" : "=r"(sp));
    if ((sp < (ULONG)myTask->tp_Task.tc_SPLower) || (sp >= (ULONG)myTask->tp_Task.tc_SPUpper))
    {
        return CHSTACK_NOMEM;
    }

    NewStackSize = (NewStackSize + 15) & ~15;   /* keep the new top 16-byte aligned */

    if (!(newStack = AllocVec68K(PowerPCBase, NewStackSize, MEMF_PUBLIC | MEMF_CLEAR)))
    {
        return CHSTACK_NOMEM;
    }

    if (!(stackMem = AllocVec68K(PowerPCBase, sizeof(struct MemList), MEMF_PUBLIC | MEMF_CLEAR)))
    {
        FreeVec68K(PowerPCBase, newStack);
        return CHSTACK_NOMEM;
    }

    /* freed with the task, as the stack it gets at creation */
    stackMem->ml_NumEntries = 1;
    stackMem->ml_ME[0].me_Un.meu_Addr = newStack;
    stackMem->ml_ME[0].me_Length = NewStackSize;
    L_AddHeadPPC(PowerPCBase, (struct List*)&myTask->tp_Task.tc_MemEntry, (struct Node*)stackMem);

    ULONG oldUpper = (ULONG)myTask->tp_Task.tc_SPUpper;
    ULONG newUpper = (ULONG)newStack + NewStackSize;

    myTask->tp_Task.tc_SPLower = newStack;
    myTask->tp_Task.tc_SPUpper = (APTR)newUpper;
    myTask->tp_StackSize = NewStackSize;

    ChangeStackSwap(oldUpper, newUpper);

    return CHSTACK_SUCCESS;
}
