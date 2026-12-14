.section .text,"ax",@progbits
.code64

.global gdt_load
.type gdt_load,@function
gdt_load:
    lgdt (%rdi)
    movw $0x10, %ax
    movw %ax, %ds
    movw %ax, %es
    movw %ax, %fs
    movw %ax, %gs
    movw %ax, %ss
    pushq $0x08
    leaq .Lgdt_cs_reloaded(%rip), %rax
    pushq %rax
    lretq
.Lgdt_cs_reloaded:
    ret
.size gdt_load, .-gdt_load

.global idt_load
.type idt_load,@function
idt_load:
    lidt (%rdi)
    ret
.size idt_load, .-idt_load

.section .note.GNU-stack,"",@progbits
