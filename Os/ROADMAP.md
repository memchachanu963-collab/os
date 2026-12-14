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
| 2. Bootloader and x86_64 entry | GRUB Multiboot2 image, 32-bit bootstrap, long-mode transition, and minimal C entry | Complete; ELF, ISO, and QEMU verified |
| 3. Kernel foundation | GDT, IDT, CPU exception stubs/dispatcher, and serial exception reporting | Complete; QEMU initialization and breakpoint test verified |
| 4. Screen output and keyboard input | Basic text/serial output and keyboard input | Not started |
| 5. Hardware interrupts | Interrupt-controller setup, IRQ routing, and device interrupt handling | Not started; IF remains disabled |
| 6. Physical and virtual memory | Memory map, physical allocator, and virtual memory primitives | Not started |
| 7. Basic device drivers | Minimal drivers needed for the target and QEMU | Not started |
| 8. Filesystem | Initial filesystem support and storage boundary | Not started |
| 9. User-space architecture | Kernel/user boundary, executable loading, and initial runtime | Not started |
| 10. Graphics and desktop environment | Display stack and graphical shell foundation | Not started |
| 11. Cyberpunk window manager and interface | Dark, animated UI with reduced-motion behavior | Not started |
| 12. Applications and system settings | Initial applications and configuration UI | Not started |

## Immediate work

1. Install and verify the freestanding `x86_64-elf` cross-toolchain; current
   QEMU verification used host GCC with `CROSS_COMPILE=`.
2. Keep external hardware interrupts disabled until interrupt-controller
   support and device handlers are implemented.
3. Proceed to the next incomplete milestone only after its QEMU tests pass.

Phase 3's CPU exception foundation does not imply hardware IRQ or device
interrupt support.
