# Multiboot2 boot and kernel foundation

## Handoff and entry

GRUB loads the ELF64 kernel through Multiboot2 and enters `_start` in 32-bit
protected mode, not 64-bit mode. At entry, EAX contains the Multiboot2 boot
magic (`0x36d76289`) and EBX the physical address of the Multiboot2 information
structure. The assembly stub saves both values before using CPUID and
establishes a known GDT, flat data segments, and a 16 KiB temporary stack.

The stub checks that CPUID is available, then requires MSR, PAE, PSE, and long
mode support. Missing boot magic or CPU features writes a short error to VGA
text memory and halts with interrupts disabled. No attempt is made to continue
in an unsupported CPU state.

Four page directories, each with 512 2 MiB pages, identity-map the first 4
GiB. The stub enables CR4.PAE, loads CR3, sets EFER.LME, enables CR0.PG, then
uses a far jump through a 64-bit code descriptor to enter long mode. The
assembly entry sets 64-bit data segments and the stack, zero-extends the
saved Multiboot2 values into the System V AMD64 argument registers, and calls
`kernel_main(uint32_t magic, uint64_t info_address)`.

The C entry initializes COM1 and validates the handoff values without
parsing/dereferencing the Multiboot2 information structure. It then installs
the kernel GDT and IDT, validates exception metadata, and reports initialization
over serial. The `int3` self-test confirms that the breakpoint exception is
reported and returns to the interrupted instruction stream. QEMU test mode
uses the `isa-debug-exit` device after the test markers.

## Build and verification

From the existing Ubuntu/WSL2 checkout:

```sh
cd /home/respawn/Ma-Babar-Duwa-OS/Os
make CROSS_COMPILE= check-tools
make CROSS_COMPILE= clean
make CROSS_COMPILE= build
make CROSS_COMPILE= iso
make CROSS_COMPILE= test
```

The empty `CROSS_COMPILE=` override selects the available Ubuntu host
`gcc`/`ld`; it does not verify the separate `x86_64-elf` cross-compiler. The
checker validates ELF64/x86_64 format, entry symbol and executable segment,
header alignment, checksum, end tag, and placement within the first 32 KiB.
The test then builds the ISO and boots it in QEMU. It requires the GDT, IDT,
exception metadata, C-entry, breakpoint report, and breakpoint-return markers
and the expected debug-exit status. For interactive serial output use
`make CROSS_COMPILE= run`; stop QEMU with Ctrl-C.

## Current limitations and troubleshooting

- The page tables are bootstrap-only: they map physical addresses 0 through
  4 GiB using 2 MiB pages. There is no physical-memory allocator or general
  virtual-memory manager.
- The kernel does not parse Multiboot2 tags or initialize memory management.
- The IDT has exception gates for vectors 0–31 and a default handler for other
  vectors. The GDT has null, ring-0 code, and ring-0 data descriptors; no TSS,
  IST, or privilege-transition stack is configured.
- The exception dispatcher reports CPU exceptions over COM1. Breakpoint
  exceptions return for the self-test; other exceptions halt. External
  hardware interrupts remain disabled and have no controller or device
  handlers.
- No user-space, storage, filesystem, graphics, or desktop components exist.
- If `make check-tools` reports missing tools, install Ubuntu under WSL2 and
  the packages documented in README.md; install a freestanding `x86_64-elf`
  GCC/binutils cross-toolchain for cross-compilation.
- If `grub-file` rejects the image, inspect the Multiboot2 header and linker
  placement with `make validate`. The build stops rather than creating an ISO
  from an unrecognized kernel.
- If QEMU exits without an expected marker, inspect
  `build/qemu-serial.log`. VGA boot errors identify invalid Multiboot2 handoff
  or missing CPU features; a missing GDT/IDT marker indicates a failure during
  descriptor initialization.
- `make test` expects QEMU's `isa-debug-exit` result of 33 (guest exit value
  `0x10`). A timeout or any other status is a test failure, not boot evidence.
