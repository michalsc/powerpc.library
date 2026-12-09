#pragma pack(push,2)
#include <exec/types.h>
#include <exec/nodes.h>
#include <exec/lists.h>
#include <powerpc/powerpc.h>
#pragma pack(pop)

#include "../libfunc.h"
#include "../support.h"

#define DFUNC(x) /* x */

void L_RemExcHandler(struct PrivatePPCBase* PowerPCBase, APTR xlock)
{
    DFUNC(kprintf("[PPC] powerpc.library/RemExcHandler(%08x)\n", xlock));

    if (xlock)
    {
        struct ExcInfo* myInfo = xlock;

        /*
         * E2: A HANDLE WITH NO ENTRY WAS NEVER LINKED (SetExcHandler above),
         * so it is freed at once. Queued for the kernel, its NULL ed_LastExc
         * would be written through by the removal (kernel.c:379-380) and
         * read by the wait below. BEYOND BOTH ORIGINALS: their RemExcHandler
         * waits on that entry with no test (powerpc.p:11487-11491;
         * ppcfunctions.p:8557-8560), and 17.13b's kernel writes through it as
         * kernel.c does (setupppc.p:4450-4454); WarpOS's kernel tests each
         * entry (powerpc.p:4313-4318).
         */
        if (myInfo->ei_ExcData.ed_LastExc)
        {
            LockMutexPPC(&PowerPCBase->pp_Mutex);

            L_AddHeadPPC(PowerPCBase,(struct List*)&PowerPCBase->pp_RemovedExc, (struct Node*)xlock);

            FreeMutexPPC(&PowerPCBase->pp_Mutex);

            CauseDECInterrupt(PowerPCBase);

            while (*(volatile ULONG*)&(myInfo->ei_ExcData.ed_LastExc->ed_Flags) & EXCF_ACTIVE);

            FreeAllExcMem(PowerPCBase, myInfo);
        }

        FreeVec68K(PowerPCBase, xlock);
    }
}

