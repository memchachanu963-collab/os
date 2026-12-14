.section .multiboot,"a",@progbits
.balign 8
multiboot2_header_start:
    .long 0xe85250d6
    .long 0
    .long multiboot2_header_end - multiboot2_header_start
    .long -(0xe85250d6 + (multiboot2_header_end - multiboot2_header_start))
    .short 0
    .short 0
    .long 8
multiboot2_header_end:

.section .text.boot,"ax",@progbits
.code32
.global _start
.type _start,@function
_start:
    cli
    cld
    movl %eax, %edx

    lgdt boot_gdt_descriptor
    ljmp $0x08, $boot_cs_ready

boot_cs_ready:
    movw $0x10, %ax
    movw %ax, %ds
    movw %ax, %es
    movw %ax, %fs
    movw %ax, %gs
    movw %ax, %ss

    movl $boot_stack_top, %esp
    movl %edx, boot_saved_magic
    movl %ebx, boot_saved_info

    cmpl $0x36d76289, boot_saved_magic
    jne boot_fail_bad_magic

    pushfl
    popl %eax
    movl %eax, %ecx
    xorl $0x00200000, %eax
    pushl %eax
    popfl
    pushfl
    popl %eax
    pushl %ecx
    popfl
    xorl %ecx, %eax
    testl $0x00200000, %eax
    jz boot_fail_no_cpuid

    xorl %eax, %eax
    cpuid
    cmpl $1, %eax
    jb boot_fail_no_cpu_features

    movl $1, %eax
    cpuid
    andl $0x68, %edx
    cmpl $0x68, %edx
    jne boot_fail_no_cpu_features

    movl $0x80000000, %eax
    cpuid
    cmpl $0x80000001, %eax
    jb boot_fail_no_long_mode

    movl $0x80000001, %eax
    cpuid
    btl $29, %edx
    jnc boot_fail_no_long_mode

    movl $boot_page_directory_pointer_table, %edi
    movl $boot_page_directory_0, %eax
    orl $0x3, %eax
    movl $4, %ecx
boot_fill_pdpt:
    movl %eax, (%edi)
    movl $0, 4(%edi)
    addl $0x1000, %eax
    addl $8, %edi
    loop boot_fill_pdpt

    movl $boot_page_directory_pointer_table, %eax
    orl $0x3, %eax
    movl %eax, boot_pml4
    movl $0, boot_pml4 + 4

    movl $boot_page_directory_0, %edi
    movl $0x83, %eax
    movl $2048, %ecx
boot_fill_page_directories:
    movl %eax, (%edi)
    movl $0, 4(%edi)
    addl $0x200000, %eax
    addl $8, %edi
    loop boot_fill_page_directories

    movl %cr4, %eax
    orl $0x30, %eax
    movl %eax, %cr4

    movl $boot_pml4, %eax
    movl %eax, %cr3

    movl $0xc0000080, %ecx
    rdmsr
    orl $0x100, %eax
    wrmsr

    movl %cr0, %eax
    orl $0x80000000, %eax
    movl %eax, %cr0

    ljmp $0x18, $boot_long_mode_entry

boot_fail_bad_magic:
    movl $boot_message_bad_magic, %esi
    jmp boot_fail

boot_fail_no_cpuid:
    movl $boot_message_no_cpuid, %esi
    jmp boot_fail

boot_fail_no_cpu_features:
    movl $boot_message_no_features, %esi
    jmp boot_fail

boot_fail_no_long_mode:
    movl $boot_message_no_long_mode, %esi

boot_fail:
    cli
    movl $0xb8000, %edi
    movb $0x4f, %ah
boot_fail_print:
    lodsb
    testb %al, %al
    jz boot_fail_halt
    movw %ax, (%edi)
    addl $2, %edi
    jmp boot_fail_print

boot_fail_halt:
    hlt
    jmp boot_fail_halt

.code64
boot_long_mode_entry:
    movw $0x20, %ax
    movw %ax, %ds
    movw %ax, %es
    movw %ax, %fs
    movw %ax, %gs
    movw %ax, %ss

    movabsq $boot_stack_top, %rsp
    xorq %rbp, %rbp
    movl boot_saved_magic(%rip), %edi
    movl boot_saved_info(%rip), %esi
    call kernel_main

boot_kernel_halt:
    cli
    hlt
    jmp boot_kernel_halt

.code32
.section .rodata.boot,"a",@progbits
boot_message_bad_magic:
    .asciz "BOOT ERROR: invalid Multiboot2 magic"
boot_message_no_cpuid:
    .asciz "BOOT ERROR: CPUID unavailable"
boot_message_no_features:
    .asciz "BOOT ERROR: CPU requires MSR, PAE and PSE"
boot_message_no_long_mode:
    .asciz "BOOT ERROR: x86_64 long mode unavailable"

.section .data.boot,"aw",@progbits
.balign 8
boot_gdt:
    .quad 0
    .quad 0x00cf9a000000ffff
    .quad 0x00cf92000000ffff
    .quad 0x00af9a000000ffff
    .quad 0x00cf92000000ffff
boot_gdt_end:
boot_gdt_descriptor:
    .word boot_gdt_end - boot_gdt - 1
    .long boot_gdt

.section .bss.boot,"aw",@nobits
.balign 4
boot_saved_magic:
    .skip 4
boot_saved_info:
    .skip 4

.balign 4096
boot_pml4:
    .skip 4096
boot_page_directory_pointer_table:
    .skip 4096
boot_page_directory_0:
    .skip 4096
boot_page_directory_1:
    .skip 4096
boot_page_directory_2:
    .skip 4096
boot_page_directory_3:
    .skip 4096

.balign 16
boot_stack_bottom:
    .skip 16384
boot_stack_top:

.section .note.GNU-stack,"",@progbits
