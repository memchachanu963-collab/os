#ifndef MA_BABAR_DUWA_INTERRUPT_H
#define MA_BABAR_DUWA_INTERRUPT_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint64_t r15;
    uint64_t r14;
    uint64_t r13;
    uint64_t r12;
    uint64_t r11;
    uint64_t r10;
    uint64_t r9;
    uint64_t r8;
    uint64_t rsi;
    uint64_t rdi;
    uint64_t rbp;
    uint64_t rdx;
    uint64_t rcx;
    uint64_t rbx;
    uint64_t rax;
    uint64_t vector;
    uint64_t error_code;
    uint64_t rip;
    uint64_t cs;
    uint64_t rflags;
} interrupt_frame_t;

_Static_assert(offsetof(interrupt_frame_t, vector) == 15 * sizeof(uint64_t),
               "interrupt register-save layout mismatch");
_Static_assert(offsetof(interrupt_frame_t, error_code) == 16 * sizeof(uint64_t),
               "interrupt error-code layout mismatch");
_Static_assert(offsetof(interrupt_frame_t, rip) == 17 * sizeof(uint64_t),
               "interrupt instruction-pointer layout mismatch");
_Static_assert(sizeof(interrupt_frame_t) == 20 * sizeof(uint64_t),
               "interrupt frame size mismatch");

void interrupt_dispatch(interrupt_frame_t *frame);

#endif
