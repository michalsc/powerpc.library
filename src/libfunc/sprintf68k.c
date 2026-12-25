/*
    Copyright © 2026 Michal Schulz <michal.schulz@gmx.de>
    https://github.com/michalsc

    This Source Code Form is subject to the terms of the
    Mozilla Public License, v. 2.0. If a copy of the MPL was not distributed
    with this file, You can obtain one at http://mozilla.org/MPL/2.0/.
*/

#include <exec/types.h>
#include <powerpc/powerpc.h>
#include <common/compiler.h>
#include <proto/exec.h>

#include "../powerpc.h"

struct PutCharData {
    int position;
    char buffer[128];
};

static void putch(REGARG(UBYTE data, "d0"), REGARG(struct PutCharData* chdata, "a3"))
{
    chdata->buffer[chdata->position++] = data;
    /* a full buffer is handed over one byte early and terminated: Emu68 prints up to the NUL */
    if (data == 0 || chdata->position == sizeof(chdata->buffer) - 1) {
        chdata->buffer[chdata->position] = 0;
        *(char**)0xbfff04 = chdata->buffer;
        chdata->position = 0;
    }

#if USE_RAWPUTCHAR
    asm volatile("move.l 4.w, a6; jsr -516(a6)"::"d"(data):"a6");
#endif
}

void L_SPrintF68K(REGARG(STRPTR Formatstring, "a0"), REGARG(APTR values, "a1"), REGARG(struct PrivatePPCBase* PowerPCBase, "a6"))
{
    struct ExecBase *SysBase = PowerPCBase->pp_Public.PPC_SysLib;
    struct PutCharData data;
    data.position = 0;

    RawDoFmt(Formatstring, values, &putch, (APTR)&data);
    return;
}