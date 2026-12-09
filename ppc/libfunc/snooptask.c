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
#pragma pack(pop)

#include "../libfunc.h"
#include "../support.h"
#include "../../src/powerpc.h"

#define DFUNC(x) x

ULONG L_SnoopTask(struct PrivatePPCBase* PowerPCBase, struct TagItem* taglist)
{
    DFUNC(kprintf("[PPC] powerpc.library/SnoopTask(%08x)\n", taglist));
    
    ULONG value;

    struct SnoopData* mySnoop = AllocVec68K(PowerPCBase, sizeof(struct SnoopData), MEMF_PUBLIC | MEMF_CLEAR);

    if (mySnoop)
    {
        if ((value = L_GetTagDataPPC(PowerPCBase, SNOOP_CODE, 0, taglist)) != 0)
        {
            mySnoop->sd_Code = (APTR)value;
            mySnoop->sd_Data = L_GetTagDataPPC(PowerPCBase, SNOOP_DATA, 0, taglist);
            mySnoop->sd_Type = L_GetTagDataPPC(PowerPCBase, SNOOP_TYPE, 0, taglist);

            /*
             * T10, REVIEW-LIB.md: ONLY SNOOP_START AND SNOOP_EXIT ARE SNOOPS. The dispatch compares
             * the type for equality with those two (functionsppc.c, supportppc.c), so a node of
             * any other type, 3 or 0x80 for instance, was listed, never called, and its address
             * was returned as the snoop ID of a good request. 17.13b (ppcfunctions.p:5830-5837,
             * :5859-5866) and WarpOS (powerpc.p:13083-13088, :13100-13105) free the node and
             * return 0 for every type but these two, and for 0.
             */
            if ((mySnoop->sd_Type != SNOOP_START) && (mySnoop->sd_Type != SNOOP_EXIT))
            {
                FreeVec68K(PowerPCBase, mySnoop);
                mySnoop = 0;
            }
            else
            {
                L_ObtainSemaphorePPC(PowerPCBase, (struct SignalSemaphorePPC*)&PowerPCBase->pp_SemSnoopList);

                L_AddHeadPPC(PowerPCBase, (struct List*)&PowerPCBase->pp_Snoop, (struct Node*)mySnoop);

                L_ReleaseSemaphorePPC(PowerPCBase, (struct SignalSemaphorePPC*)&PowerPCBase->pp_SemSnoopList);
            }
        }
        else
        {
            FreeVec68K(PowerPCBase, mySnoop);
            mySnoop = 0;
        }
    }

    return (ULONG)mySnoop;
}
