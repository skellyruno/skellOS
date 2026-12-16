# SkellOS R1 — freestanding research foundation

Development branch only; do not install on physical systems.
Implemented fixed-capacity frame-slot reservation/ownership with generation
handles, cooperative scheduling state machine, x86 Multiboot entry, serial
self-test and ELF32 freestanding build. Hosted GCC and Clang ASan/UBSan each
passed 104096 randomized ownership/accounting and scheduler comparisons.
Linked kernel passed static Multiboot, executable entry, non-WX segment and
non-executable stack metadata checks. These are ELF properties, not runtime
memory protection (paging absent). Actual emulator boot pending.

No hardware memory-map ingestion, context switching, page tables, interrupts,
user mode, filesystem, secure boot, drivers or SkellLang application ABI yet.
Generation exhaustion is conservatively retired on allocation; available
count can include exhausted slots until scanned. Single-threaded only.

Hosted: cmake -S . -B hosted && cmake --build hosted && ctest --test-dir hosted.
Kernel: bash build-kernel.sh on Linux with GNU assembler, GCC and linker.
CI runs separate Windows/Linux hosted builds and bounded QEMU boot test.
