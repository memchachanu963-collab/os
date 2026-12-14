# Multiboot2 boot path

## Handoff and entry

GRUB loads the ELF64 kernel through its Multiboot2 protocol and enters
`_start` in 32-bit protected mode, not 64-bit mode. At entry, EAX must contain
the Multiboot2 boot magic (`0x36d76289`) and EBX the physical address of the
Multiboot2 information structure. The assembly stub saves both values before
using CPUID and establishes a known GDT, flat data segments, and a 16 KiB
temporary stack.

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

The minimal C entry initializes COM1 and reports
`MA BABAR DUWA OS: 64-bit kernel entry reached` over serial. It checks the
handoff values but deliberately does not parse/dereference the Multiboot2
information structure. QEMU test mode uses the `isa-debug-exit` device after
printing the success marker.

## Build and verification

From Ubuntu/WSL2 with the tools listed in the project README:

```sh
cd /mnt/c/Users/Respawn/Downloads/Os
export BUILD_DIR="$HOME/build/ma-babar-duwa-os"
export PYTHONDONTWRITEBYTECODE=1
make check-tools
make clean BUILD_DIR="$BUILD_DIR"
make test BUILD_DIR="$BUILD_DIR"
```

`make test` runs the validator's valid/invalid ELF tests, builds the kernel,
checks the ELF and Multiboot2 header with `grub-file` and the Python checker,
produces an ISO, then boots it in QEMU. The checker verifies ELF64/x86_64
format, entry symbol and executable segment, header alignment, checksum, end
tag, and placement within the first 32 KiB. The ISO and QEMU log are written
under `$BUILD_DIR` in the WSL Linux filesystem. The test requires the exact
C-entry serial marker and expected debug-exit status. For an interactive
serial view use `make run BUILD_DIR="$BUILD_DIR"`; stop QEMU with Ctrl-C.

## Current limitations and troubleshooting

- The page tables are bootstrap-only: they map physical addresses 0 through
  4 GiB using 2 MiB pages. There is no physical-memory allocator or general
  virtual-memory manager.
- The kernel does not parse Multiboot2 tags, install an IDT, enable
  interrupts, or handle devices beyond polling COM1 for the boot message.
- No user-space, storage, filesystem, graphics, or desktop components exist.
- If `make check-tools` reports missing tools, install Ubuntu under WSL2 and
  install `build-essential`, `bison`, `flex`, `libgmp-dev`, `libmpc-dev`,
  `libmpfr-dev`, `texinfo`, `grub-common`, `grub-pc-bin`, `xorriso`,
  `qemu-system-x86`, `mtools`, `python3`, `coreutils`, and `grep`; also install
  a freestanding `x86_64-elf` GCC/binutils cross-toolchain.
- If `grub-file` rejects the image, inspect the Multiboot2 header and linker
  placement with `make validate`. The build stops rather than creating an ISO
  from an unrecognized kernel.
- If QEMU exits without the expected marker, inspect
  `$BUILD_DIR/qemu-serial.log`. VGA boot errors identify invalid Multiboot2 handoff
  or missing CPU features; no marker after successful GRUB loading indicates
  a failure before or during the long-mode C handoff.
- `make test` expects QEMU's `isa-debug-exit` result of 33 (guest exit value
  `0x10`). A timeout or any other status is a test failure, not boot evidence.
