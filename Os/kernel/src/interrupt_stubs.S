.section .text,"ax",@progbits
.code64

.macro ISR_NO_ERROR number
.global exception_stub_\number
.type exception_stub_\number,@function
exception_stub_\number:
    pushq $0
    pushq $\number
    jmp interrupt_common_stub
.size exception_stub_\number, .-exception_stub_\number
.endm

.macro ISR_ERROR_CODE number
.global exception_stub_\number
.type exception_stub_\number,@function
exception_stub_\number:
    pushq $\number
    jmp interrupt_common_stub
.size exception_stub_\number, .-exception_stub_\number
.endm

ISR_NO_ERROR 0
ISR_NO_ERROR 1
ISR_NO_ERROR 2
ISR_NO_ERROR 3
ISR_NO_ERROR 4
ISR_NO_ERROR 5
ISR_NO_ERROR 6
ISR_NO_ERROR 7
ISR_ERROR_CODE 8
ISR_NO_ERROR 9
ISR_ERROR_CODE 10
ISR_ERROR_CODE 11
ISR_ERROR_CODE 12
ISR_ERROR_CODE 13
ISR_ERROR_CODE 14
ISR_NO_ERROR 15
ISR_NO_ERROR 16
ISR_ERROR_CODE 17
ISR_NO_ERROR 18
ISR_NO_ERROR 19
ISR_NO_ERROR 20
ISR_ERROR_CODE 21
ISR_NO_ERROR 22
ISR_NO_ERROR 23
ISR_NO_ERROR 24
ISR_NO_ERROR 25
ISR_NO_ERROR 26
ISR_NO_ERROR 27
ISR_NO_ERROR 28
ISR_ERROR_CODE 29
ISR_ERROR_CODE 30
ISR_NO_ERROR 31

.global interrupt_default_stub
.type interrupt_default_stub,@function
interrupt_default_stub:
    pushq $0
    pushq $255
    jmp interrupt_common_stub
.size interrupt_default_stub, .-interrupt_default_stub

.type interrupt_common_stub,@function
interrupt_common_stub:
    cld
    pushq %rax
    pushq %rbx
    pushq %rcx
    pushq %rdx
    pushq %rbp
    pushq %rdi
    pushq %rsi
    pushq %r8
    pushq %r9
    pushq %r10
    pushq %r11
    pushq %r12
    pushq %r13
    pushq %r14
    pushq %r15

    movq %rsp, %rdi
    movq %rsp, %rbx
    andq $-16, %rsp
    call interrupt_dispatch
    movq %rbx, %rsp

    popq %r15
    popq %r14
    popq %r13
    popq %r12
    popq %r11
    popq %r10
    popq %r9
    popq %r8
    popq %rsi
    popq %rdi
    popq %rbp
    popq %rdx
    popq %rcx
    popq %rbx
    popq %rax
    addq $16, %rsp
    iretq
.size interrupt_common_stub, .-interrupt_common_stub

.section .note.GNU-stack,"",@progbits
