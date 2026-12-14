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

CFLAGS := -std=gnu11 -O2 -Wall -Wextra -Werror \
	-ffreestanding -fno-stack-protector -fno-pic -fno-pie \
	-m64 -mcmodel=small -mno-red-zone -mno-mmx -mno-sse -mno-sse2 -msoft-float
ASFLAGS := -m64 -ffreestanding -fno-pic -fno-pie -mno-red-zone
LDFLAGS := -m elf_x86_64 -z max-page-size=0x1000 -T linker.ld

REQUIRED_TOOLS := $(CC) $(CROSS_COMPILE)as $(LD) \
	$(GRUB_FILE) $(GRUB_MKRESCUE) xorriso $(QEMU) $(PYTHON) timeout grep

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

$(BUILD_DIR):
	mkdir -p $@

$(BUILD_DIR)/entry.o: kernel/src/boot.S | $(BUILD_DIR)
	$(CC) $(ASFLAGS) -c $< -o $@

$(BUILD_DIR)/kernel.o: kernel/src/kernel.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/kernel.elf: $(BUILD_DIR)/entry.o $(BUILD_DIR)/kernel.o linker.ld
	$(LD) $(LDFLAGS) -o $@ $(BUILD_DIR)/entry.o $(BUILD_DIR)/kernel.o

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

test-validator:
	$(PYTHON) -m unittest discover -s tests -v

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
	if ! grep -Fq 'MA BABAR DUWA OS: 64-bit kernel entry reached' $(BUILD_DIR)/qemu-serial.log; then \
	  printf '%s\n' 'Kernel entry marker was not found in QEMU serial output.' >&2; \
	  exit 1; \
	fi; \
	printf '%s\n' 'PASS: QEMU reached the 64-bit C kernel entry.'

clean:
	@if [ -d "$(BUILD_DIR)" ]; then \
	  rm -rf -- "$(BUILD_DIR)"; \
	  printf 'Removed %s/\n' "$(BUILD_DIR)"; \
	else \
	  printf 'Nothing to clean (%s/ does not exist).\n' "$(BUILD_DIR)"; \
	fi
