global outb                     ; make outb visible to C

; void outb(unsigned short port, unsigned char data);
; the arguments are on the stack: [esp+4] = port, [esp+8] = data
outb:
    mov al, [esp + 8]           ; the byte to send
    mov dx, [esp + 4]           ; the port number
    out dx, al                  ; send it
    ret