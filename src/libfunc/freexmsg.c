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
#include <exec/ports.h>
#include <powerpc/powerpc.h>
#include <common/compiler.h>
#include <proto/exec.h>
#include <proto/powerpc.h>

#include "../support.h"
#include "../powerpc.h"
#include "../constants.h"
#include "../libfunc.h"
#include "../powerpc_private.h"

void L_FreeXMsg(REGARG(struct Message * myXMsg, "a0"), REGARG(struct PrivatePPCBase *PowerPCBase, "a6"))
{
    DFUNC(bug("[PPC] powerpc.library/FreeXMsg(%08lx)\n", (ULONG)myXMsg));

    /*
     * F6: A PPC XMsg GOES TO THE PPC. AllocXMsgPPC's block is pooled PPC
     * memory with MAGIC_COOKIE at msg-16 (functionsppc.c myAllocVecPPC, the
     * line flushed by myAllocXMsgPPC); FreeVec32 took its size word at msg-4
     * for an AllocVec pointer and corrupted the memory list. Such a block, or
     * one with the type PutXMsgPPC sets (GortInt now keeps it on delivery,
     * support68k.c), is freed by FreeXMsgPPC through RunPPC, as WarpOS
     * (powerpc.s:1151-1154). FreeXMsgPPC frees a 68k block the 68k way, so a
     * stray one still ends right. 17.13b called FreeVec32 only (its
     * powerpc.s:4246-4249).
     */
    if ((myXMsg) && ((((ULONG*)myXMsg)[-4] == MAGIC_COOKIE) || (myXMsg->mn_Node.ln_Type == NT_XMSGPPC)))
    {
        struct PPCArgs pa;
        LONG i;

        for (i = 0; i < (LONG)(sizeof(pa) / 4); i++)
        {
            ((ULONG*)&pa)[i] = 0;
        }
        pa.PP_Code    = (APTR)PowerPCBase;
        pa.PP_Offset  = _LVOFreeXMsgPPC;
        pa.PP_Regs[0] = (ULONG)PowerPCBase;     //r3
        pa.PP_Regs[1] = (ULONG)myXMsg;          //r4
        RunPPC(&pa);
        return;
    }

    FreeVec32((APTR)myXMsg);
    return;
}
