#include "serial.h"

#include <stddef.h>

#define COM1_PORT 0x3f8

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

void serial_initialize(void)
{
    outb(COM1_PORT + 1, 0x00);
    outb(COM1_PORT + 3, 0x80);
    outb(COM1_PORT, 0x01);
    outb(COM1_PORT + 1, 0x00);
    outb(COM1_PORT + 3, 0x03);
    outb(COM1_PORT + 2, 0xc7);
    outb(COM1_PORT + 4, 0x0b);
}

void serial_write(const char *text)
{
    while (*text != '\0') {
        if (*text == '\n') {
            serial_write_char('\r');
        }
        serial_write_char(*text);
        ++text;
    }
}

void serial_write_dec(uint64_t value)
{
    char digits[20];
    size_t count = 0;

    do {
        digits[count++] = (char)('0' + value % 10);
        value /= 10;
    } while (value != 0);

    while (count != 0) {
        serial_write_char(digits[--count]);
    }
}

void serial_write_hex(uint64_t value)
{
    static const char digits[] = "0123456789abcdef";
    int shift;

    serial_write("0x");
    for (shift = 60; shift >= 0; shift -= 4) {
        serial_write_char(digits[(value >> shift) & 0x0f]);
    }
}
