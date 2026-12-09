/*
    Copyright © 2026 Michal Schulz <michal.schulz@gmx.de>
    https://github.com/michalsc

    This Source Code Form is subject to the terms of the
    Mozilla Public License, v. 2.0. If a copy of the MPL was not distributed
    with this file, You can obtain one at http://mozilla.org/MPL/2.0/.
*/

#pragma pack(push,2)
#include <exec/types.h>
#include <devices/timer.h>
#include <powerpc/powerpc.h>
#pragma pack(pop)

#include "support.h"

#define DFUNC(x) x

void LockMutexPPC(volatile ULONG *mutex)
{
    for (;;) {
        /* spin on plain loads, no reservation traffic while the lock is held */
        while (__atomic_load_n(mutex, __ATOMIC_RELAXED) != 0)
            ;

        ULONG expected = 0;
        if (__atomic_compare_exchange_n(mutex, &expected, -1,
                                        true,              /* weak: a lost reservation just re-spins */
                                        __ATOMIC_ACQUIRE,  /* isync on success */
                                        __ATOMIC_RELAXED)) /* nothing needed on the retry path */
            return;
    }
}

LONG TryMutexPPC(volatile ULONG *mutex)
{
    /* cheap pre-check, no reservation taken */
    if (__atomic_load_n(mutex, __ATOMIC_RELAXED) != 0)
        return 0;

    int32_t expected = 0;
    return __atomic_compare_exchange_n(mutex, &expected, -1,
                                       true,              /* weak: one lwarx/stwcx., no retry loop */
                                       __ATOMIC_ACQUIRE,  /* success: ctrl dep + isync */
                                       __ATOMIC_ACQUIRE)  /* failure: isync too, like the original */
           ? -1 : 0;
}

void FreeMutexPPC(volatile ULONG *mutex)
{
    __atomic_store_n(mutex, 0, __ATOMIC_RELEASE);   /* lwsync; stw */
}
