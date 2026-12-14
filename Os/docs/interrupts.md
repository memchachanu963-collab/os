# GDT, IDT, and CPU exception foundation

## Global Descriptor Table

The kernel GDT is an aligned array of three 8-byte descriptors:

| Index | Selector | Descriptor | Purpose |
|---:|---:|---|---|
| 0 | `0x00` | Null | Required unused descriptor |
| 1 | `0x08` | `0x00af9a000000ffff` | Present ring-0 executable, readable 64-bit code |
| 2 | `0x10` | `0x00cf92000000ffff` | Present ring-0 writable data |

`gdt_initialize` builds a 10-byte packed GDTR (`uint16_t limit`, `uint64_t
base`) and calls the assembly loader. The loader executes `lgdt`, reloads data
segment registers with `0x10`, then performs a far return through `0x08` to
reload CS. In long mode, the code descriptor's L bit selects 64-bit execution;
the data descriptor remains a conventional writable data segment.

There is no TSS descriptor, privilege-level transition, or dedicated
interrupt stack yet.

## Interrupt Descriptor Table

The IDT contains 256 entries aligned to 16 bytes. Each gate is 16 bytes:

| Byte offset | Width | Field |
|---:|---:|---|
| 0 | 16 bits | Handler address bits 0–15 |
| 2 | 16 bits | Code selector (`0x08`) |
| 4 | 3 bits | IST index (currently 0); remaining bits reserved |
| 5 | 4 bits | Gate type (`0xE`, 64-bit interrupt gate) |
| 5 | 3 bits | DPL (`0`, ring 0) |
| 5 | 1 bit | Present (`1`) |
| 6 | 16 bits | Handler address bits 16–31 |
| 8 | 32 bits | Handler address bits 32–63 |
| 12 | 32 bits | Reserved |

All gates are present ring-0 interrupt gates (`type_attributes = 0x8e`).
Vectors 0–31 have dedicated exception stubs; other vectors point to a default
stub. IDTR is a packed 10-byte limit/base structure. The IDT is loaded with
`lidt` while maskable interrupts remain disabled.

## Exception stubs and frame

The stub macros normalize exceptions with and without a CPU-pushed error code
to the same stack shape: vector, error code, saved RIP, CS, and RFLAGS. The
common assembly path clears DF, saves all general-purpose registers, aligns
the stack for the System V AMD64 call, invokes `interrupt_dispatch`, restores
the registers, discards the normalized vector/error fields, and returns with
`iretq`. Compile-time offset/size assertions keep the C frame definition in
sync with the assembly push order.

CPU exceptions 0–31 have names and metadata. Error-code vectors modeled by
this implementation are 8, 10–14, 17, 21, 29, and 30. The dispatcher prints
the exception number, name, error code (when present), and saved RIP through
COM1. Breakpoint vector 3 is recoverable so the boot test can execute `int3`
and verify the return path. All other CPU exceptions report and halt.

## Verification and limitations

`make CROSS_COMPILE= test-validator` runs the Multiboot2 checker tests and a
host-compiled test for descriptor layouts and exception metadata.
`make CROSS_COMPILE= test` additionally builds the ELF and ISO, then boots the
image in QEMU and verifies GDT/IDT initialization, metadata validation,
the existing 64-bit kernel marker, exception output, and breakpoint return.

Verified QEMU serial output:

```text
GDT: initialized
IDT: initialized
CPU exception metadata: validated
MA BABAR DUWA OS: 64-bit kernel entry reached
Multiboot2 magic and information pointer received
EXCEPTION 3: Breakpoint; error code: none; RIP=0x000000000010123b
IDT breakpoint test: returned
PASS: QEMU reached the 64-bit C kernel entry.
```

The default handler for non-exception vectors is only a safety placeholder;
it does not configure or acknowledge a PIC/APIC. Hardware interrupts remain
disabled. No TSS/IST, nested-exception recovery, user-mode gates, or device IRQ
handlers are implemented. The bootstrap still identity-maps only the first
4 GiB and the kernel does not parse the Multiboot2 information tags.
