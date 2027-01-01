/*
    Copyright © 2026 Michal Schulz <michal.schulz@gmx.de>
    https://github.com/michalsc

    This Source Code Form is subject to the terms of the
    Mozilla Public License, v. 2.0. If a copy of the MPL was not distributed
    with this file, You can obtain one at http://mozilla.org/MPL/2.0/.
*/

#ifndef _CONFIG_H
#define _CONFIG_H

#define HAVE_FPU            1
#define HAVE_ALTIVEC        0
#define HAVE_SEGMENTS       0
#define HAVE_BAT            0

/*
    HAVE_MMU: MMU support is built in (ppc/mmu.c), switched on at boot by properties of
    /emu68/diag, set by the ppc overlay (Emu68 src/overlays/ppc.dts):
      powerpc-mmu       the kernel and tasks run with MSR[IR] and MSR[DR] set. BATs map
                        0x00000000 - 0x6fffffff one to one, a hashed page table the PPC
                        ROM and boot stack, anything else is mapped on first access
                        (data or code, DSI or ISI).
      powerpc-mmu-test  as powerpc-mmu, plus tests of the MMU before the first task.
    Neither set, or HAVE_MMU 0: MSR[IR] and MSR[DR] are never set.
*/
#define HAVE_MMU            1

#define STARTUP_DOORBELL    0xffefff80
#define GLOBAL_PPCBASE      0xffeffffc

#endif /* _CONFIG_H */
