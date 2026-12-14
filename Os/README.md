# Ma Babar Duwa OS

Ma Babar Duwa OS is a from-scratch x86_64 operating-system project. Its planned
kernel is freestanding C with x86_64 assembly, bootstrapped by GRUB and tested
in QEMU. It is not a Linux distribution or a reskin of another operating
system.

> **Current status: Phase 2 boot path and Phase 3 kernel foundation are
> implemented and verified in QEMU.** The current test run used Ubuntu 24.04
> WSL's host GCC via `CROSS_COMPILE=`; an `x86_64-elf` cross-compiler is not
> installed in that environment.

## Project layout

```text
boot/grub/       GRUB configuration and boot-image inputs
kernel/include/  Kernel headers
kernel/src/      Freestanding x86_64 bootstrap assembly and kernel C
user/include/    Future user-space headers (kept separate from the kernel)
user/src/        Future user-space programs and runtime
docs/            Subsystem documentation
scripts/         Build-time validation helpers
linker.ld        ELF64 kernel linker script
README.md        Project overview and setup
ROADMAP.md       Milestones and implementation status
ARCHITECTURE.md  Design constraints and subsystem boundaries
Makefile         Kernel, validation, ISO, and QEMU targets
```

## Development environment

Use Ubuntu 24.04 under WSL2 as the build host and QEMU as the virtual test
machine. Keep generated build output in the WSL Linux home directory. Boot
images are only opened by QEMU; never target physical drives, partitions, or
the Windows bootloader. WSL2 stores Linux files in its host-managed virtual
disk. WSL and package installation modify the host; run those commands only
with the required Windows and Ubuntu administrator permissions. Otherwise,
ask your administrator rather than attempting an unapproved installation.

### Install Ubuntu 24.04 on WSL2

In an elevated PowerShell terminal:

```powershell
wsl --update
wsl --set-default-version 2
wsl --install -d Ubuntu-24.04
wsl --list --verbose
```

Restart Windows if requested. Confirm `Ubuntu-24.04` is listed with version
`2`, launch it with `wsl -d Ubuntu-24.04`, and complete its first-run Linux
user setup.

### Install Ubuntu packages

In Ubuntu:

```sh
sudo apt update
sudo apt install build-essential bison flex libgmp-dev libmpc-dev \
  libmpfr-dev texinfo wget xz-utils grub-common grub-pc-bin xorriso \
  qemu-system-x86 mtools python3 coreutils grep
```

### Build a pinned `x86_64-elf` cross-compiler

This follows the [OSDev GCC cross-compiler guide](https://wiki.osdev.org/GCC_Cross-Compiler)
and pins GNU Binutils 2.44 and GCC 14.2.0. Build it under the Linux home
directory, not under `/mnt/c`:

```sh
export TARGET=x86_64-elf
export PREFIX="$HOME/opt/cross"
export PATH="$PREFIX/bin:$PATH"
mkdir -p "$HOME/src" "$PREFIX"
cd "$HOME/src"

wget https://ftp.gnu.org/gnu/binutils/binutils-2.44.tar.xz
wget https://ftp.gnu.org/gnu/gcc/gcc-14.2.0/gcc-14.2.0.tar.xz
tar -xf binutils-2.44.tar.xz
tar -xf gcc-14.2.0.tar.xz

mkdir -p build-binutils
cd build-binutils
../binutils-2.44/configure --target="$TARGET" --prefix="$PREFIX" \
  --with-sysroot --disable-nls --disable-werror
make -j2
make install

cd "$HOME/src/gcc-14.2.0"
./contrib/download_prerequisites
cd "$HOME/src"
mkdir -p build-gcc
cd build-gcc
../gcc-14.2.0/configure --target="$TARGET" --prefix="$PREFIX" \
  --disable-nls --enable-languages=c --without-headers
make -j2 all-gcc
make -j2 all-target-libgcc
make install-gcc
make install-target-libgcc

export PATH="$PREFIX/bin:$PATH"
x86_64-elf-gcc -dumpmachine
x86_64-elf-gcc --version
x86_64-elf-as --version
x86_64-elf-ld --version
```

`-dumpmachine` must print `x86_64-elf`. Keep the `PATH` export in the Ubuntu
shell used for the build, or add it to your shell profile for future sessions.
A Linux-hosted compiler such as `x86_64-linux-gnu-gcc` is not a substitute for
the configured `x86_64-elf` target.

### Build and boot test

From Ubuntu WSL, build in the existing Linux checkout:

```sh
cd /home/respawn/Ma-Babar-Duwa-OS/Os
make CROSS_COMPILE= check-tools
make CROSS_COMPILE= clean
make CROSS_COMPILE= build
make CROSS_COMPILE= iso
make CROSS_COMPILE= test
```

`CROSS_COMPILE=` selects the available host `gcc`/`ld`; use the default
`x86_64-elf-` prefix after installing the documented cross-compiler. `make
test` runs Python validator tests and the descriptor/exception metadata test,
validates the ELF and Multiboot2 header, builds the ISO, and boots it in QEMU.
It requires the GDT, IDT, exception-metadata, kernel-entry, and breakpoint
return serial markers and the expected QEMU debug-exit status. A timeout or a
missing marker is failure, not boot evidence. For interactive QEMU serial
output use `make CROSS_COMPILE= run` and stop it with Ctrl-C.

`make validate` checks the ELF image with GRUB's `grub-file` and the project's
Python standard-library validator. The latter checks ELF64/x86_64 format,
Multiboot2 header placement in the first 32 KiB, checksum, alignment, and end
tag. `make test-validator` runs focused tests for valid headers, invalid
checksums, and header placement. Build output is kept under `$(BUILD_DIR)`
(default `build/`; the commands above use `$HOME/build/ma-babar-duwa-os`).
`make clean` removes only the selected build directory.

The kernel installs a three-entry GDT and a 256-entry IDT before reporting
readiness. Exception vectors 0–31 have dedicated stubs and serial reporting;
the breakpoint exception is exercised and returns, while other CPU exceptions
halt. Hardware interrupts remain disabled. See [docs/boot.md](docs/boot.md)
for the boot and exception details, limitations, and troubleshooting. There
is no filesystem, hardware interrupt controller support, graphics, or user
space yet.

## Design identity

The future graphical environment will use a dark cyberpunk visual language:
near-black and charcoal surfaces, cyan/purple/magenta accents, restrained
glows, and reduced-motion support. This is a design constraint for the later
graphics phases, not a feature implemented by this scaffold.
