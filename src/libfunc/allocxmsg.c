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
#include "../powerpc_private.h"

struct Message* L_AllocXMsg(REGARG(ULONG bodysize, "d0"), REGARG(struct MsgPort* replyport, "a0"), REGARG(struct PPCBase* PowerPCBase, "a6"))
{
    struct Message* myXMsg;

    DFUNC(bug("[PPC] powerpc.library/AllocXMsg(%08lx, %08lx)\n", bodysize, (ULONG)replyport));

    /*
     * F8 (REVIEW-LIB.md): THE HEADER IS PART OF THE MESSAGE. This added 31 to the
     * body and rounded to 32, so the block and mn_Length were sizeof(struct
     * Message), 20 bytes, short of header plus body: a body of 64 gave 64, where
     * the PPC side's AllocXMsgPPC gives 96 (functionsppc.c:3417). A program that
     * copied or forwarded a message by its mn_Length lost the last 20 bytes.
     * 17.13b adds the header, "add.l #MN_SIZE+31,d0 / and.l #-32,d0"
     * (powerpc.s:4226-4227), and writes that number to mn_Length (:4236); WarpOS
     * adds MN_SIZE (powerpc.s:1119) and the autodoc counts the body from the
     * header: THIS MATCHES 17.13b. Test: tests/xmsgfree.
     */
    bodysize += sizeof(struct Message) + 31;
    bodysize &= -32;

    myXMsg = (struct Message*)AllocVec32(bodysize, MEMF_PUBLIC|MEMF_CLEAR);

    if (myXMsg)
    {
        myXMsg->mn_ReplyPort = replyport;
        myXMsg->mn_Length = bodysize;
        return myXMsg;
    }

    return NULL;
}
