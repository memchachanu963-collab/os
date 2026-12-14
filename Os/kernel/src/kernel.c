#include <stdint.h>

#include "exception_metadata.h"
#include "gdt.h"
#include "idt.h"
#include "serial.h"

#define MULTIBOOT2_BOOTLOADER_MAGIC 0x36d76289u

static void qemu_exit(uint8_t code)
{
    __asm__ volatile ("outb %0, %1" : : "a"(code), "Nd"(0xf4));
}

static void halt_forever(void)
{
    for (;;) {
        __asm__ volatile ("cli; hlt");
    }
}

void kernel_main(uint32_t multiboot_magic, uint64_t multiboot_info_address)
{
    __asm__ volatile ("cli" : : : "memory");
    serial_initialize();

    if (multiboot_magic != MULTIBOOT2_BOOTLOADER_MAGIC ||
        multiboot_info_address == 0) {
        serial_write("BOOT ERROR: invalid Multiboot2 handoff\n");
        qemu_exit(0x11);
        halt_forever();
    }

    gdt_initialize();
    serial_write("GDT: initialized\n");

    idt_initialize();
    serial_write("IDT: initialized\n");

    if (!cpu_exception_metadata_validate()) {
        serial_write("BOOT ERROR: CPU exception metadata is invalid\n");
        qemu_exit(0x11);
        halt_forever();
    }
    serial_write("CPU exception metadata: validated\n");

    serial_write("MA BABAR DUWA OS: 64-bit kernel entry reached\n");
    serial_write("Multiboot2 magic and information pointer received\n");

    __asm__ volatile ("int3");
    serial_write("IDT breakpoint test: returned\n");

    qemu_exit(0x10);
    halt_forever();
}
