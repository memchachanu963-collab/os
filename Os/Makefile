SHELL := /bin/sh
.DEFAULT_GOAL := help

BUILD_DIR := build
ISO_ROOT := $(BUILD_DIR)/iso-root
CROSS_COMPILE ?= x86_64-elf-
CC = $(CROSS_COMPILE)gcc
LD = $(CROSS_COMPILE)ld
GRUB_FILE ?= grub-file
GRUB_MKRESCUE ?= grub-mkrescue
QEMU ?= qemu-system-x86_64
PYTHON ?= python3
HOST_CC ?= cc

CFLAGS := -std=gnu11 -O2 -Wall -Wextra -Werror \
	-ffreestanding -fno-stack-protector -fno-pic -fno-pie \
	-m64 -mcmodel=small -mno-red-zone -mno-mmx -mno-sse -mno-sse2 \
	-msoft-float -Ikernel/include
ASFLAGS := -m64 -ffreestanding -fno-pic -fno-pie -mno-red-zone
LDFLAGS := -m elf_x86_64 -z max-page-size=0x1000 -T linker.ld

REQUIRED_TOOLS := $(CC) $(CROSS_COMPILE)as $(LD) \
	$(HOST_CC) $(GRUB_FILE) $(GRUB_MKRESCUE) xorriso $(QEMU) \
	$(PYTHON) timeout grep

.PHONY: all help check-tools build validate iso run test test-validator clean

all: iso

help:
	@printf '%s\n' \
	  'Ma Babar Duwa OS - Multiboot2 boot milestone' \
	  '  make check-tools  Check cross-toolchain, GRUB, xorriso, QEMU, and Python' \
	  '  make build        Build and validate the ELF64 kernel' \
	  '  make validate     Validate ELF64 and Multiboot2 header placement' \
	  '  make iso          Build the bootable GRUB ISO' \
	  '  make run          Boot the ISO in QEMU with serial output' \
	  '  make test-validator Run focused ELF/header validator tests' \
	  '  make test         Verify C-kernel entry via QEMU serial and debug exit' \
	  '  make clean        Remove generated build output'

check-tools:
	@missing=0; \
	for tool in $(REQUIRED_TOOLS); do \
	  if command -v "$$tool" >/dev/null 2>&1; then \
	    printf 'found:   %s\n' "$$tool"; \
	  else \
	    printf 'missing: %s\n' "$$tool"; \
	    missing=1; \
	  fi; \
	done; \
	if [ "$$missing" -ne 0 ]; then \
	  printf '%s\n' 'Install missing dependencies in Ubuntu/WSL2; see README.md.'; \
	  exit 1; \
	fi

validate: $(BUILD_DIR)/multiboot2.valid

$(BUILD_DIR)/.dir:
	mkdir -p $(BUILD_DIR)
	touch $@

KERNEL_OBJECTS := \
	$(BUILD_DIR)/entry.o \
	$(BUILD_DIR)/kernel.o \
	$(BUILD_DIR)/serial.o \
	$(BUILD_DIR)/gdt.o \
	$(BUILD_DIR)/idt.o \
	$(BUILD_DIR)/exception.o \
	$(BUILD_DIR)/exception_metadata.o \
	$(BUILD_DIR)/descriptor_load.o \
	$(BUILD_DIR)/interrupt_stubs.o

$(BUILD_DIR)/entry.o: kernel/src/boot.S | $(BUILD_DIR)/.dir
	$(CC) $(ASFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: kernel/src/%.c | $(BUILD_DIR)/.dir
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: kernel/src/%.S | $(BUILD_DIR)/.dir
	$(CC) $(ASFLAGS) -c $< -o $@

$(BUILD_DIR)/kernel.elf: $(KERNEL_OBJECTS) linker.ld
	$(LD) $(LDFLAGS) -o $@ $(KERNEL_OBJECTS)

$(BUILD_DIR)/multiboot2.valid: $(BUILD_DIR)/kernel.elf scripts/check_multiboot2.py
	$(GRUB_FILE) --is-x86-multiboot2 $(BUILD_DIR)/kernel.elf
	$(PYTHON) scripts/check_multiboot2.py $(BUILD_DIR)/kernel.elf
	touch $@

build: $(BUILD_DIR)/multiboot2.valid

iso: $(BUILD_DIR)/ma-babar-duwa-os.iso

$(BUILD_DIR)/ma-babar-duwa-os.iso: $(BUILD_DIR)/multiboot2.valid boot/grub/grub.cfg
	mkdir -p $(ISO_ROOT)/boot/grub
	cp $(BUILD_DIR)/kernel.elf $(ISO_ROOT)/boot/kernel.elf
	cp boot/grub/grub.cfg $(ISO_ROOT)/boot/grub/grub.cfg
	$(GRUB_MKRESCUE) -o $@ $(ISO_ROOT)

run: iso
	$(QEMU) -m 256M -cdrom $(BUILD_DIR)/ma-babar-duwa-os.iso \
		-boot order=d -serial stdio -monitor none \
		-no-reboot -no-shutdown

$(BUILD_DIR)/test_exception_metadata: tests/test_exception_metadata.c \
		kernel/src/exception_metadata.c kernel/include/descriptor.h \
		kernel/include/exception_metadata.h kernel/include/interrupt.h | $(BUILD_DIR)/.dir
	$(HOST_CC) -std=gnu11 -O2 -Wall -Wextra -Werror -Ikernel/include \
		tests/test_exception_metadata.c kernel/src/exception_metadata.c -o $@

test-validator: $(BUILD_DIR)/test_exception_metadata
	$(PYTHON) -m unittest discover -s tests -v
	$(BUILD_DIR)/test_exception_metadata

test: test-validator iso
	@rm -f -- $(BUILD_DIR)/qemu-serial.log; \
	timeout 20s $(QEMU) -m 256M -cdrom $(BUILD_DIR)/ma-babar-duwa-os.iso \
	  -boot order=d -display none -serial file:$(BUILD_DIR)/qemu-serial.log \
	  -monitor none -no-reboot -no-shutdown \
	  -device isa-debug-exit,iobase=0xf4,iosize=0x04; \
	status=$$?; \
	if [ -f $(BUILD_DIR)/qemu-serial.log ]; then \
	  cat $(BUILD_DIR)/qemu-serial.log; \
	fi; \
	if [ "$$status" -ne 33 ]; then \
	  printf 'QEMU returned %s; expected debug-exit status 33.\n' "$$status" >&2; \
	  exit 1; \
	fi; \
	for marker in \
	  'GDT: initialized' \
	  'IDT: initialized' \
	  'CPU exception metadata: validated' \
	  'MA BABAR DUWA OS: 64-bit kernel entry reached' \
	  'EXCEPTION 3: Breakpoint' \
	  'error code: none' \
	  'IDT breakpoint test: returned'; do \
	  if ! grep -Fq "$$marker" $(BUILD_DIR)/qemu-serial.log; then \
	    printf 'Missing QEMU serial marker: %s\n' "$$marker" >&2; \
	    exit 1; \
	  fi; \
	done; \
	printf '%s\n' 'PASS: QEMU reached the 64-bit C kernel entry.'

clean:
	@if [ -d "$(BUILD_DIR)" ]; then \
	  rm -rf -- "$(BUILD_DIR)"; \
	  printf 'Removed %s/\n' "$(BUILD_DIR)"; \
	else \
	  printf 'Nothing to clean (%s/ does not exist).\n' "$(BUILD_DIR)"; \
	fi
