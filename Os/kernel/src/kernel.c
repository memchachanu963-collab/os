#include <stdint.h>

#define COM1_PORT 0x3f8
#define MULTIBOOT2_BOOTLOADER_MAGIC 0x36d76289u

static inline void outb(uint16_t port, uint8_t value)
{
    __asm__ volatile ("outb %0, %1" : : "a"(value), "Nd"(port));
}

static inline uint8_t inb(uint16_t port)
{
    uint8_t value;
    __asm__ volatile ("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

static void serial_initialize(void)
{
    outb(COM1_PORT + 1, 0x00);
    outb(COM1_PORT + 3, 0x80);
    outb(COM1_PORT, 0x01);
    outb(COM1_PORT + 1, 0x00);
    outb(COM1_PORT + 3, 0x03);
    outb(COM1_PORT + 2, 0xc7);
    outb(COM1_PORT + 4, 0x0b);
}

static void serial_write_char(char character)
{
    uint32_t attempts;

    for (attempts = 0; attempts < 1000000; ++attempts) {
        if ((inb(COM1_PORT + 5) & 0x20) != 0) {
            outb(COM1_PORT, (uint8_t)character);
            return;
        }
    }
}

static void serial_write(const char *text)
{
    while (*text != '\0') {
        if (*text == '\n') {
            serial_write_char('\r');
        }
        serial_write_char(*text);
        ++text;
    }
}

static void qemu_exit(uint8_t code)
{
    outb(0xf4, code);
}

static void halt_forever(void)
{
    for (;;) {
        __asm__ volatile ("cli; hlt");
    }
}

void kernel_main(uint32_t multiboot_magic, uint64_t multiboot_info_address)
{
    serial_initialize();

    if (multiboot_magic != MULTIBOOT2_BOOTLOADER_MAGIC ||
        multiboot_info_address == 0) {
        serial_write("BOOT ERROR: invalid Multiboot2 handoff\n");
        qemu_exit(0x11);
        halt_forever();
    }

    serial_write("MA BABAR DUWA OS: 64-bit kernel entry reached\n");
    serial_write("Multiboot2 magic and information pointer received\n");

    qemu_exit(0x10);
    halt_forever();
}
