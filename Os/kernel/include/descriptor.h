#ifndef MA_BABAR_DUWA_DESCRIPTOR_H
#define MA_BABAR_DUWA_DESCRIPTOR_H

#include <stddef.h>
#include <stdint.h>

typedef struct __attribute__((packed)) {
    uint16_t limit;
    uintptr_t base;
} descriptor_table_pointer_t;

typedef struct __attribute__((packed, aligned(16))) {
    uint16_t offset_low;
    uint16_t selector;
    uint8_t ist;
    uint8_t type_attributes;
    uint16_t offset_middle;
    uint32_t offset_high;
    uint32_t reserved;
} idt_gate_t;

_Static_assert(sizeof(descriptor_table_pointer_t) == 10,
               "x86_64 descriptor-table pointer must be 10 bytes");
_Static_assert(sizeof(idt_gate_t) == 16, "IDT gate must be 16 bytes");
_Static_assert(_Alignof(idt_gate_t) == 16, "IDT gates must be 16-byte aligned");
_Static_assert(offsetof(idt_gate_t, offset_high) == 8,
               "IDT gate offset-high field has the wrong layout");

#endif
