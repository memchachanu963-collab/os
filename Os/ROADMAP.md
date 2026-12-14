# Development roadmap

## Current plan

Establish a maintainable freestanding x86_64 project layout, document the
architecture and WSL2/QEMU toolchain, then implement only the next incomplete
milestone. Keep each milestone bootable once boot support exists; do not claim
boot success without testing the resulting image in QEMU.

## Milestones

| Phase | Scope | Status |
|---|---|---|
| 1. Development environment and project structure | Repository layout, setup instructions, architecture notes, and build entry points | Complete |
| 2. Bootloader and x86_64 entry | GRUB Multiboot2 image, 32-bit bootstrap, long-mode transition, and minimal C entry | Implemented; build/QEMU verification pending |
| 3. Kernel initialization | Early kernel initialization beyond the Phase 2 serial entry marker | Not started |
| 4. Screen output and keyboard input | Basic text/serial output and keyboard input | Not started |
| 5. GDT, IDT, and interrupts | Descriptor tables, exception paths, and interrupt handling | Not started |
| 6. Physical and virtual memory | Memory map, physical allocator, and virtual memory primitives | Not started |
| 7. Basic device drivers | Minimal drivers needed for the target and QEMU | Not started |
| 8. Filesystem | Initial filesystem support and storage boundary | Not started |
| 9. User-space architecture | Kernel/user boundary, executable loading, and initial runtime | Not started |
| 10. Graphics and desktop environment | Display stack and graphical shell foundation | Not started |
| 11. Cyberpunk window manager and interface | Dark, animated UI with reduced-motion behavior | Not started |
| 12. Applications and system settings | Initial applications and configuration UI | Not started |

## Immediate work

1. Install and verify an Ubuntu WSL2 distribution and the required cross
   toolchain, GRUB utilities, `xorriso`, and QEMU.
2. Run `make build`, `make validate`, `make iso`, and `make test`; record actual
   build and QEMU output before marking Phase 2 verified.
3. Only after the boot test passes, proceed to Phase 3 kernel initialization.

No phase after the current incomplete milestone should be started early.
