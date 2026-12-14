#include "exception_metadata.h"

const char *const cpu_exception_names[CPU_EXCEPTION_COUNT] = {
    "Divide Error",
    "Debug",
    "Non-Maskable Interrupt",
    "Breakpoint",
    "Overflow",
    "Bound Range Exceeded",
    "Invalid Opcode",
    "Device Not Available",
    "Double Fault",
    "Coprocessor Segment Overrun",
    "Invalid TSS",
    "Segment Not Present",
    "Stack-Segment Fault",
    "General Protection Fault",
    "Page Fault",
    "Reserved",
    "x87 Floating-Point Exception",
    "Alignment Check",
    "Machine Check",
    "SIMD Floating-Point Exception",
    "Virtualization Exception",
    "Control Protection Exception",
    "Reserved",
    "Reserved",
    "Reserved",
    "Reserved",
    "Reserved",
    "Reserved",
    "Hypervisor Injection Exception",
    "VMM Communication Exception",
    "Security Exception",
    "Reserved"
};

bool cpu_exception_has_error_code(uint64_t vector)
{
    switch (vector) {
    case 8:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 17:
    case 21:
    case 29:
    case 30:
        return true;
    default:
        return false;
    }
}

bool cpu_exception_metadata_validate(void)
{
    static const uint32_t error_code_mask = UINT32_C(0x60227d00);
    uint32_t vector;

    for (vector = 0; vector < CPU_EXCEPTION_COUNT; ++vector) {
        bool expected_error_code = (error_code_mask & (UINT32_C(1) << vector)) != 0;

        if (cpu_exception_names[vector] == 0 ||
            cpu_exception_names[vector][0] == '\0' ||
            cpu_exception_has_error_code(vector) != expected_error_code) {
            return false;
        }
    }
    return true;
}
