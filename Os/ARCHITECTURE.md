# Architecture

## Goals and constraints

- Implement an independent 64-bit x86 operating system; do not use a hosted
  operating system kernel as the product kernel.
- Target the Intel Core i5-6300U first, with QEMU as the safe, repeatable test
  environment.
- Keep the kernel freestanding and separate from future user-space code.
- Prefer C for kernel logic and x86_64 assembly only where required for entry,
  CPU state, and low-level routines.
- Avoid unnecessary runtime dependencies and keep bootable milestones small.
- Preserve the dark cyberpunk identity for the later graphical phases while
  keeping animation efficient and supporting reduced motion.

## Implemented boot path

GRUB loads the ELF64 kernel through Multiboot2. Its `_start` assembly entry
assumes the protocol's 32-bit protected-mode handoff, validates the boot magic,
saves the information address, establishes a known GDT and temporary stack,
and checks CPUID, MSR, PAE, PSE, and long-mode capabilities. It creates page
tables that identity-map physical memory from 0 through 4 GiB using 2 MiB
pages, enables PAE/paging and EFER.LME, then far-jumps to a 64-bit code segment.
The 64-bit stub passes the saved magic and information address in the System V
AMD64 argument registers to `kernel_main`.

The kernel is linked as ELF64 at 1 MiB. The low physical placement and
identity-mapped entry path are intentional for this initial transition, so the
compiler uses `-mcmodel=small`, not `-mcmodel=kernel` (which targets the high
half). It is freestanding, does not link a host C library, disables the red
zone, and avoids SIMD/floating-point instructions before CPU state management
exists.

The path is implemented, but has not been built or booted in QEMU in the
current environment. A successful run must be established using `make test`,
not inferred from the source.

## Component boundaries

- `boot/`: GRUB configuration and boot-image inputs. Boot-time code stays
  distinct from kernel services.
- `kernel/`: freestanding bootstrap assembly and kernel C. The current kernel
  only establishes the C entry and writes a serial marker.
- `user/`: reserved for future user-space headers, runtime, and programs.
  User-space code must not be silently folded into the kernel.
- `docs/`: subsystem contracts, build notes, and test procedures.

## Build and test strategy

Build from Ubuntu on WSL2 with the freestanding `x86_64-elf` toolchain. GNU
Make compiles and links the kernel, `grub-file` and a Python checker validate
the Multiboot2 header, GRUB utilities and `xorriso` produce an ISO, and QEMU
boots it. `make test` validates the serial marker and debug-exit status. Keep
generated output under `build/`. No physical disk or partition operations are
part of the development workflow.

The bootstrap maps only the first 4 GiB and uses 2 MiB pages. It does not parse
Multiboot2 tags, create an IDT, enable interrupts, or initialize general
memory management. See [docs/boot.md](docs/boot.md) for detailed handoff,
testing, limitations, and troubleshooting.

## Deferred subsystems

Screen and keyboard I/O, GDT/IDT and interrupts, physical/virtual memory,
device drivers, filesystem, user-space, graphics, window management, and
applications are all future milestones. Their implementation and behavior
must not be represented as present before they are built and tested.
