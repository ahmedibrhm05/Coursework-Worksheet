global loader                   ; entry symbol for ELF

MAGIC_NUMBER equ 0x1BADB002     ; multiboot magic number
FLAGS        equ 0x0            ; multiboot flags
CHECKSUM     equ -MAGIC_NUMBER  ; magic + flags + checksum must equal 0

section .text
align 4                         ; header must be 4-byte aligned
    dd MAGIC_NUMBER
    dd FLAGS
    dd CHECKSUM

loader:                         ; entry point named in the linker script
    mov eax, 0xCAFEBABE         ; the one thing this OS does
.loop:
    jmp .loop                   ; loop forever
    