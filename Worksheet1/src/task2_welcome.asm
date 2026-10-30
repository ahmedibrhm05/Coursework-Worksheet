%include "asm_io.inc"

segment .data
prompt_name db "Enter your name: ", 0
prompt_num  db "How many times (51-99)? ", 0
welcome     db "Welcome, ", 0
err         db "Error: number must be more than 50 and less than 100", 0

segment .bss
user_name resb 64            ; room to store up to 63 letters + the end marker

segment .text
global asm_main
asm_main:
    enter 0,0
    pusha

    ; ask for the name
    mov eax, prompt_name
    call print_string
    mov ebx, user_name       ; ebx points at where the next letter goes
read_loop:
    call read_char           ; next typed character comes back in al
    cmp al, 10               ; 10 = Enter key
    je read_done             ; Enter pressed, stop reading
    mov [ebx], al            ; store the letter
    inc ebx                  ; move to the next slot
    jmp read_loop
read_done:
    mov byte [ebx], 0        ; end the string with a 0

    ; ask for the number
    mov eax, prompt_num
    call print_string
    call read_int
    mov ecx, eax             ; ecx = how many times to print

    ; check 50 < number < 100
    cmp ecx, 50
    jle bad                  ; 50 or less: too small
    cmp ecx, 100
    jge bad                  ; 100 or more: too big

print_loop:
    mov eax, welcome
    call print_string
    mov eax, user_name
    call print_string
    call print_nl
    dec ecx                  ; one fewer left to print
    jnz print_loop           ; if ecx is not 0, go round again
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