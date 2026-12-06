#include <exec/types.h>
#include <exec/ports.h>
#include <powerpc/powerpc.h>
#include <common/compiler.h>
#include <proto/exec.h>
#include <proto/powerpc.h>

#include "../powerpc.h"
#include "../powerpc_private.h"

#define DFUNC(x) x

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
