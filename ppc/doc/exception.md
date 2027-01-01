# Register usage on exception entry

sprg3 = r0
sprg2 = lr
spr 945 (KSCRATCH0) = srr0
spr 946 (KSCRATCH1) = srr1 (briefly r4, before the stack is chosen)

spr 944 = PowerPC Base

SPRG0 and SPRG1 are not used by the exception path. SPRG0 is set once in `Start()` to point at
32 bytes of scratch memory (`SPRG0_SCRATCH`, the top of the boot stack) and never written again;
SPRG1 is free. This is what WarpOS does and what iFUSION relies on: its guest exception trampoline
reads SPRG0 as a pointer, writes four words there, and overwrites SPRG1 (see support.h).

## The kernel stack

The kernel runs on the boot stack, 64 KB below the ROM (`KSTACK_LOW` to `KSTACK_TOP`, support.h):

- exception from a task (r1 outside that range): the frame is built at `KSTACK_TOP`, with the
  task's r1 as back chain. A task's r1 need not be usable by the kernel: iFUSION's guest runs with
  its own r1, a guest address, and the kernel runs untranslated;
- exception with r1 already on the kernel stack (nested, or from the idle loop): the frame is built
  below that r1, as before.

The idle loop also starts at `KSTACK_TOP`. It never shares the stack with an exception from a task,
because it is restarted fresh every time the kernel returns to it (`ResetIdleFrame`).

There is some stack space reserved on the exception entry, defined as STACK_ALLOC_SIZE. This
one consists of RED_ZONE_SIZE of 256 bytes and additional 32 bytes giving enough room for link
frame. On this stack temporary variables (if any) are placed:

0(r1) - back chain: the interrupted r1 (StoreFrame stores it as GPR[1])
4(r1) - CR register
8(r1) - r4
