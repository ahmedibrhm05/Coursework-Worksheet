global loader                   ; entry symbol for ELF
extern sum_of_three             ; these three functions live in the C file
extern multiply
extern max_of_two

MAGIC_NUMBER      equ 0x1BADB002
FLAGS             equ 0x0
CHECKSUM          equ -MAGIC_NUMBER
KERNEL_STACK_SIZE equ 4096      ; 4 KB of stack

section .bss
align 4
kernel_stack:                   ; start of the reserved memory
    resb KERNEL_STACK_SIZE      ; reserve it (starts empty)

section .text
align 4
    dd MAGIC_NUMBER
    dd FLAGS
    dd CHECKSUM

loader:
    mov esp, kernel_stack + KERNEL_STACK_SIZE   ; stack grows DOWN, so start at the top

    push dword 30               ; sum_of_three(1000, 200, 30): last argument first
    push dword 200
    push dword 1000
    call sum_of_three           ; answer comes back in eax (1230)
    add esp, 12                 ; remove the 3 arguments (3 x 4 bytes)

    push dword 34               ; multiply(12, 34)
    push dword 12
    call multiply               ; eax = 408
    add esp, 8

    push dword 4000             ; max_of_two(5000, 4000)
    push dword 5000
    call max_of_two             ; eax = 5000
    add esp, 8

.loop:
    jmp .loop                   ; loop forever