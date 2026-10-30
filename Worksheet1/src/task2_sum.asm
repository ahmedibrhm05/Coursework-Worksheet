%include "asm_io.inc"

segment .data
msg db "Sum = ", 0

segment .bss
array resd 100               ; room for 100 four-byte numbers

segment .text
global asm_main
asm_main:
    enter 0,0
    pusha

    ; fill the array with 1 to 100
    mov ecx, 0               ; ecx = index, starts at 0
fill:
    cmp ecx, 100
    jge fill_done            ; stop when index reaches 100
    mov eax, ecx
    inc eax                  ; value = index + 1
    mov [array + ecx*4], eax ; store it (each item is 4 bytes)
    inc ecx
    jmp fill
fill_done:

    ; add up the array
    mov edx, 0               ; edx = running total
    mov ecx, 0
sum_loop:
    cmp ecx, 100
    jge sum_done
    add edx, [array + ecx*4]
    inc ecx
    jmp sum_loop
sum_done:

    mov eax, msg
    call print_string
    mov eax, edx
    call print_int
    call print_nl

    popa
    mov eax, 0
    leave
    ret