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

#define DFUNC(x) x

APTR L_CreatePoolPPC(struct PrivatePPCBase* PowerPCBase, ULONG flags, ULONG puddle_size, ULONG thres_size)
{
    DFUNC(kprintf("[PPC] powerpc.library/CreatePoolPPC(%08x, %08x, %08x)\n", puddle_size, thres_size, flags));
    
    struct poolHeader* myPoolHeader = 0;

    if (puddle_size >= thres_size)
    {
        if ((myPoolHeader = AllocVec68K(PowerPCBase, sizeof(struct poolHeader), flags)) != NULL)
        {
            puddle_size = (puddle_size + 31) & -32;
            L_NewListPPC(PowerPCBase, (struct List*)&myPoolHeader->ph_PuddleList);
            L_NewListPPC(PowerPCBase, (struct List*)&myPoolHeader->ph_BlockList);

            myPoolHeader->ph_Requirements = flags;
            myPoolHeader->ph_PuddleSize = puddle_size;
            myPoolHeader->ph_ThresholdSize = thres_size;

            L_AddHeadPPC(PowerPCBase, &PowerPCBase->pp_ThisPPCProc->tp_TaskPools, (struct Node*)&myPoolHeader->ph_Node);
        }
    }

    return myPoolHeader;
}
