# Upstream: Dennis van der Boon's powerpc.library

This library is a port of the C powerpc.library by Dennis van der Boon (Hedeon),
https://github.com/DvdBoon/powerpc.library (MIT licence), to Emu68. This file records how far it has been
compared with upstream, and the iFUSION requirements that upstream documents.

## Last sync

| | |
|---|---|
| Upstream commit reviewed | `64048e3b4fda31ec4c0c0f198a0db01dafdfca7b` ("Both readmes: the bus clock is measured at start-up", 2026-12-31 16:28 +0100) |
| Upstream version at that commit | 17.17, dated 24.12.26 (`2e15dec`) |
| Previous baseline | `0463b8b` ("Up to three windows for the memory of a 512 MB Harrier") |
| Reviewed on | 2027-01-01 |
| Landed here in | `4a3ab63` "Syncing a little with powerpc.library from Hedeon" (and `c5cc806` for SMALLCONTEXT) |

The 12 upstream commits after `0463b8b`, and what became of them:

| Upstream | Subject | Here |
|---|---|---|
| `346c78a` | Pool memory is cleared only when the pool asks for it | ported: `AllocatePPC(..., flags)` clears only with `MEMF_CLEAR`; `AllocPooledPPC` passes `ph_Requirements` |
| `34adc63` | A1200 with a Mediator TX: programs load from a disk whose driver cannot use PPC memory | not needed (Mediator/PCI specific) |
| `26ec073` | Crashed PPC functions return an error, no PPC tasks left behind, no lost signals in WaitPPC | not ported; to be compared separately |
| `9e3b3bf` | A PPC task that keeps calling the kernel no longer stops the other PPC tasks | ported: `CPUStats` works from the time since the last sample (150 ms), `pp_FlagReschedule` only cleared, `pp_BusyCounter` = 1 |
| `592c7db` | prirule.h: the comment about a task without a share is up to date | comment only |
| `69ee4e0` | Freeing PPC memory twice no longer blocks the PPC memory of all other programs | ported: `DeallocatePPC` checks everything before writing and returns an error; `FreePooledPPC` releases the semaphore before `HaltError` |
| `83626bf` | Both readmes: a section for owners of an A1200 with a Mediator 1200 TX | not needed (documentation, Mediator) |
| `93d7a11` | Build the library with GCC and GNU binutils | not needed (build system) |
| `fffeea7` | Start hunk 0 with moveq #-1,d0 / rts again | not needed (build system) |
| `664c109` | Add the sources of the test programs | used: `tests/` (adapted for Emu68, see `tests/README.md`) |
| `8ad57b8` | Measure the bus clock at start-up | not needed: on Emu68 the bus clock is 4 × CNTFRQ |
| `64048e3` | Both readmes: the bus clock is measured at start-up | documentation only |

Also taken from upstream in the same round, not tied to one of these commits: the SMALLCONTEXT exception handler
path (`SmallExcCall` in `ppc/kernel.c`, written for this library, with upstream's `kernel.s` `_SmallExcHandler` as the
reference for what the handler gets), and per-task MMU state (BAT0–3, SR0–15, SDR1, `tp_Table`), prompted by
upstream's `tests/mmustate.c`.

For the next sync: `git log 64048e3..origin/main` in a clone of upstream.

## iFUSION requirements (from upstream's sources)

iFUSION (the Mac emulator) relies on WarpOS details that upstream found by analysing its binary and fixed one by one.
State in this library on 2027-01-01:

| Requirement | Upstream | Here |
|---|---|---|
| `sc` with `'HOST'`/`'SERV'` in r3/r4 (selector in r5) is not a `struct SysCall*`: hand it to the registered handlers without dereferencing r3 | `HOSTSERV_MAGIC_R3/R4`, `kernel.c` | done |
| SMALLCONTEXT handlers get `XContext` with `xco_ExcID` at +0 and `xco_R3` at +4 (iFUSION's `exc_sc` reads +4) | `_SmallExcHandler` | done (`SmallExcCall`, `c5cc806`) |
| A task's own MMU state survives exceptions: iFUSION zeroes the BAT0 uppers, sets N (and a VSID tag) in the SRs, and installs its own table through `tp_Table` (offset 0x92 in `struct TaskPPC`, written as `stw r0,0x92(r5)`) | `kernel.s` MMU in/out | done (`ppc/mmu.c`, `MMUSaveState`/`MMURestoreState`; offset 0x92 checked). Upstream's VSID-tag shortcut (no TLB flush for tagged tasks) is a Sonnet speed measure; Emu68 drops translations on an SDR1 change by itself |
| `EXCATTR_TIMEDREMOVAL`: the tag's value is a pointer to a two-word timebase `[high, low]` (iFUSION passes `&DecDeadline[0]`) | `ed_TimeBasePtr` | done (`excTimedDue`; `tests/timedexc` passes) |
| The decrementer is not restarted after every exception: iFUSION traps on every privileged instruction, and its `mtdec` emulation sets DEC to 100 to be called back | `kernel.c`, FIXES.md "STAGE 5" | done (`decShorten`, DEC written only after the decrementer and when switching tasks) |
| `tc_Switch`/`tc_Launch` called by the PPC scheduler when `TF_SWITCH` (bit 6) / `TF_LAUNCH` (bit 7) are set in `tc_Flags` (iFUSION installs `tc_Launch` at `0x46`, clears `TF_LAUNCH` at `0x0E`) | `kernel.c` | done |
| Dummy warp.library with a jump table to LVO −414, and PPC functions `CalcTableSize` (−276), `AddAddrSpace` (−282), `RemoveAddrSpace` (−384), `ReadRC` (−402), called from PPC code as `lwz r0,LVO+2(r3)` with WarpBase in r3 | `libinit.c`, `functionsppc.c` | done (`src/warp.c`). Upstream's reason to allocate it in PPC memory does not apply on Emu68 (the PPC sees all Amiga memory) |
| The mirror process puts its original `pr_CurrentDir` back before it ends (iFUSION's poll task `CurrentDir()`s the Shell's lock without `DupLock`) | `support68k.c` | done (`src/process.c`) |
| **SPRG0 is a persistent pointer** set once at init to writable scratch (at least 16 bytes, upstream uses 32), which exception entry never overwrites; **SPRG1 is destroyed** by iFUSION. Its guest exception trampoline does `mfspr r1,SPRG0`, writes four words at 0(r1)..12(r1) and `mtspr SPRG1,r1` | SRR0/SRR1 staged in page zero (`zp_ExcSRR0/1`), SPRG0 → `zp_ExcScratch[8]` | done (2027-01-01; boot and WarpOS tests pass, iFUSION itself not tried): SRR0/SRR1 staged in Emu68's new `KSCRATCH0/1` (SPR 945/946); SPRG0 = `SPRG0_SCRATCH`, 32 bytes at the top of the boot stack (0xffefffe0), set once in `Start()`; SPRG2/SPRG3 stay the entry's scratch (iFUSION does not use them). Needs an Emu68 build with SPR 945/946 |
| **The kernel uses its own exception stack**, not the interrupted r1: iFUSION's guest runs with its own r1 live, a guest address | `ZP_EXCSTACK`, nesting depth counter, `kernel.s` | done (2027-01-01; boot and WarpOS tests pass, iFUSION itself not tried): the boot stack (0xffef0000–`KSTACK_TOP`) is the kernel stack; an exception whose r1 is outside it builds its frame at `KSTACK_TOP` (back chain = the task's r1), one whose r1 is on it (nested, idle loop) stays. No depth counter needed |

With these, iFUSION should get as far on Emu68 as on upstream's library.

First try (2027-01-01): iFUSION crashes with `[PPC] UNIMPLEMENTED 00000000 @ 00208780` and nothing else in the log. Parked for now.
