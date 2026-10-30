%include "asm_io.inc"

segment .data
msg          db "Sum = ", 0
prompt_start db "Enter start of range (1-100): ", 0
prompt_end   db "Enter end of range (1-100): ", 0
err          db "Error: invalid range", 0

segment .bss
array resd 100

segment .text
global asm_main
asm_main:
    enter 0,0
    pusha

    ; fill the array with 1 to 100
    mov ecx, 0
fill:
    cmp ecx, 100
    jge fill_done
    mov eax, ecx
    inc eax                  ; value = index + 1
    mov [array + ecx*4], eax
    inc ecx
    jmp fill
fill_done:

    ; ask for the range
    mov eax, prompt_start
    call print_string
    call read_int
    mov ebx, eax             ; ebx = start

    mov eax, prompt_end
    call print_string
    call read_int
    mov esi, eax             ; esi = end

    ; check the range is valid
    cmp ebx, 1
    jl bad                   ; start must be at least 1
    cmp esi, 100
    jg bad                   ; end must be at most 100
    cmp ebx, esi
    jg bad                   ; start must not be after end

    ; sum array items start..end
    mov edx, 0               ; edx = running total
    mov ecx, ebx
    dec ecx                  ; array index = start - 1
sum_loop:
    cmp ecx, esi             ; stop once index reaches end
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
    jmp done

bad:
    mov eax, err
    call print_string
    call print_nl

done:
    popa
    mov eax, 0
    leave
    ret