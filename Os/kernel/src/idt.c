#include "descriptor.h"
#include "exception_metadata.h"
#include "idt.h"

#define DECLARE_EXCEPTION_STUB(number) extern void exception_stub_##number(void)
DECLARE_EXCEPTION_STUB(0);
DECLARE_EXCEPTION_STUB(1);
DECLARE_EXCEPTION_STUB(2);
DECLARE_EXCEPTION_STUB(3);
DECLARE_EXCEPTION_STUB(4);
DECLARE_EXCEPTION_STUB(5);
DECLARE_EXCEPTION_STUB(6);
DECLARE_EXCEPTION_STUB(7);
DECLARE_EXCEPTION_STUB(8);
DECLARE_EXCEPTION_STUB(9);
DECLARE_EXCEPTION_STUB(10);
DECLARE_EXCEPTION_STUB(11);
DECLARE_EXCEPTION_STUB(12);
DECLARE_EXCEPTION_STUB(13);
DECLARE_EXCEPTION_STUB(14);
DECLARE_EXCEPTION_STUB(15);
DECLARE_EXCEPTION_STUB(16);
DECLARE_EXCEPTION_STUB(17);
DECLARE_EXCEPTION_STUB(18);
DECLARE_EXCEPTION_STUB(19);
DECLARE_EXCEPTION_STUB(20);
DECLARE_EXCEPTION_STUB(21);
DECLARE_EXCEPTION_STUB(22);
DECLARE_EXCEPTION_STUB(23);
DECLARE_EXCEPTION_STUB(24);
DECLARE_EXCEPTION_STUB(25);
DECLARE_EXCEPTION_STUB(26);
DECLARE_EXCEPTION_STUB(27);
DECLARE_EXCEPTION_STUB(28);
DECLARE_EXCEPTION_STUB(29);
DECLARE_EXCEPTION_STUB(30);
DECLARE_EXCEPTION_STUB(31);
#undef DECLARE_EXCEPTION_STUB

typedef void (*interrupt_stub_t)(void);

extern void interrupt_default_stub(void);
extern void idt_load(const descriptor_table_pointer_t *pointer);

static interrupt_stub_t const exception_stubs[CPU_EXCEPTION_COUNT] = {
    exception_stub_0, exception_stub_1, exception_stub_2, exception_stub_3,
    exception_stub_4, exception_stub_5, exception_stub_6, exception_stub_7,
    exception_stub_8, exception_stub_9, exception_stub_10, exception_stub_11,
    exception_stub_12, exception_stub_13, exception_stub_14, exception_stub_15,
    exception_stub_16, exception_stub_17, exception_stub_18, exception_stub_19,
    exception_stub_20, exception_stub_21, exception_stub_22, exception_stub_23,
    exception_stub_24, exception_stub_25, exception_stub_26, exception_stub_27,
    exception_stub_28, exception_stub_29, exception_stub_30, exception_stub_31
};

static idt_gate_t idt[256] __attribute__((aligned(16)));
static descriptor_table_pointer_t idtr;

static void idt_set_gate(uint16_t vector, interrupt_stub_t handler)
{
    uintptr_t address = (uintptr_t)handler;
    idt_gate_t *gate = &idt[vector];

    gate->offset_low = (uint16_t)address;
    gate->selector = 0x08;
    gate->ist = 0;
    gate->type_attributes = 0x8e;
    gate->offset_middle = (uint16_t)(address >> 16);
    gate->offset_high = (uint32_t)(address >> 32);
    gate->reserved = 0;
}

void idt_initialize(void)
{
    uint16_t vector;

    for (vector = 0; vector < 256; ++vector) {
        idt_set_gate(vector, interrupt_default_stub);
    }
    for (vector = 0; vector < CPU_EXCEPTION_COUNT; ++vector) {
        idt_set_gate(vector, exception_stubs[vector]);
    }

    idtr.limit = (uint16_t)(sizeof(idt) - 1);
    idtr.base = (uintptr_t)idt;
    idt_load(&idtr);
}
