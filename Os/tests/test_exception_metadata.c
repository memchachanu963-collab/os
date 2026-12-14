#include "descriptor.h"
#include "exception_metadata.h"
#include "interrupt.h"

#include <stdio.h>
#include <string.h>

static const char *const expected_names[CPU_EXCEPTION_COUNT] = {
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

int main(void)
{
    static const uint32_t expected_error_code_mask = UINT32_C(0x60227d00);
    uint32_t vector;

    if (!cpu_exception_metadata_validate()) {
        fputs("FAIL: exception metadata self-validation failed\n", stderr);
        return 1;
    }

    for (vector = 0; vector < CPU_EXCEPTION_COUNT; ++vector) {
        bool expected_error_code =
            (expected_error_code_mask & (UINT32_C(1) << vector)) != 0;

        if (strcmp(cpu_exception_names[vector], expected_names[vector]) != 0 ||
            cpu_exception_has_error_code(vector) != expected_error_code) {
            fprintf(stderr, "FAIL: exception metadata mismatch at vector %u\n",
                    vector);
            return 1;
        }
    }

    puts("PASS: descriptor layouts and all CPU exception metadata");
    return 0;
}
