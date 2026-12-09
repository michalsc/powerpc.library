/*
    Copyright © 2026 Michal Schulz <michal.schulz@gmx.de>
    https://github.com/michalsc

    This Source Code Form is subject to the terms of the
    Mozilla Public License, v. 2.0. If a copy of the MPL was not distributed
    with this file, You can obtain one at http://mozilla.org/MPL/2.0/.
*/

#ifndef _ASMSTUBS_H
#define _ASMSTUBS_H

#include <exec/execbase.h>
#include <common/compiler.h>
#include "powerpc.h"

void Run68KCode(REGARG(struct ExecBase* SysBase, "a6"), REGARG(struct PPCArgs* args, "a0"));

#endif /* _ASMSTUBS_H */
