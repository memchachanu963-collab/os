#include "descriptor.h"
#include "gdt.h"

static const uint64_t gdt[3] __attribute__((aligned(16))) = {
    0,
    0x00af9a000000ffff,
    0x00cf92000000ffff
};

static descriptor_table_pointer_t gdtr;

extern void gdt_load(const descriptor_table_pointer_t *pointer);

void gdt_initialize(void)
{
    gdtr.limit = (uint16_t)(sizeof(gdt) - 1);
    gdtr.base = (uintptr_t)gdt;
    gdt_load(&gdtr);
}
