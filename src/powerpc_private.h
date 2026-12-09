/*
    Copyright © 2025-2026 Michal Schulz <michal.schulz@gmx.de>
    https://github.com/michalsc

    This Source Code Form is subject to the terms of the
    Mozilla Public License, v. 2.0. If a copy of the MPL was not distributed
    with this file, You can obtain one at http://mozilla.org/MPL/2.0/.
*/

#ifndef _POWERPC_PRIVATE_H
#define _POWERPC_PRIVATE_H

#include <common/compiler.h>

void kprintf(REGARG(const char * msg, "a0"), REGARG(void * args, "a1"));

#define bug(string, ...) \
    do { ULONG args[] = {0, __VA_ARGS__}; kprintf(string, &args[1]); } while(0)

#define USE_RAWPUTCHAR  0

#endif /* _POWERPC_PRIVATE_H */
