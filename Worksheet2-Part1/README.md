# Worksheet 2 Part 1: Starting a Tiny OS

A kernel that boots with GRUB, calls C from assembly and drives the text-mode framebuffer. Built on csctcloud with `nasm`, `gcc -m32`, `ld` and `genisoimage`, and run in QEMU.

```
Worksheet2-Part1/
  Makefile, .gitignore
  source/    loader.asm, link.ld, kmain.c, functions.c
  drivers/   framebuffer.c, framebuffer.h, io.asm
  iso/boot/grub/menu.lst
```

`make` builds `os.iso`, `make run` boots it in QEMU, and `make clean` removes all build output.

![Clean build](screenshots/build.png)

## Task 1: Booting the kernel

The loader changed as the tasks went on. The Task 1 version is in commit `cb9a855`, the Task 2 version in `30ace50`, and the current `loader.asm` is the final Task 3 version.

GRUB loads the kernel listed in `menu.lst` (`kernel /boot/kernel.elf`), but only if it finds a multiboot header at the start of the file. The Task 1 `loader.asm` writes three 4-byte values that must add up to 0:

```nasm
MAGIC_NUMBER equ 0x1BADB002
FLAGS        equ 0x0
CHECKSUM     equ -MAGIC_NUMBER

    dd MAGIC_NUMBER
    dd FLAGS
    dd CHECKSUM

loader:
    mov eax, 0xCAFEBABE
.loop:
    jmp .loop
```

The kernel writes `0xCAFEBABE` into `eax` and loops forever, since there is no operating system to return to.

`link.ld` loads the kernel at 1 MB, because memory below that is used by GRUB, the BIOS and memory-mapped I/O, and aligns each section to 4 KB:

```
ENTRY(loader)
SECTIONS {
    . = 0x00100000;
    .text ALIGN (0x1000) : { *(.text) }
```

The Makefile assembles and links `kernel.elf`, copies it and `stage2_eltorito` into `iso/boot/grub`, and builds the ISO with `genisoimage`. `make run` starts QEMU with `-d cpu -D logQ.txt`, which logs the CPU registers.

GRUB loaded the 0x13-byte kernel at 0x100000. The entry point is 0x10000c, 12 bytes in, straight after the header:

```
kernel /boot/kernel.elf
   [Multiboot-elf, <0x100000:0x13:0x0>, shtab=0x1010c8, entry=0x10000c]
```

![GRUB booting the kernel](screenshots/task1_boot.png)

The CPU log shows the value written to `eax`:

```
$ grep -i -m1 "eax=cafebabe" logQ.txt
EAX=cafebabe EBX=0002cd80 ECX=00000001 EDX=00000000
```

![EAX=cafebabe in the CPU log](screenshots/task1_eax.png)

## Task 2: Calling C from assembly

C needs a stack. `loader.asm` reserves 4 KB in `.bss` and points `esp` at the top, because the stack grows downwards:

```nasm
KERNEL_STACK_SIZE equ 4096

section .bss
kernel_stack:
    resb KERNEL_STACK_SIZE

loader:
    mov esp, kernel_stack + KERNEL_STACK_SIZE
```

The C files are compiled with no standard library, startup code or OS-dependent features:

```make
CFLAGS = -m32 -ffreestanding -nostdlib -nostdinc -fno-builtin -fno-stack-protector -fno-pie -fno-pic -nostartfiles -nodefaultlibs -Wall -Wextra -Werror -c
```

`functions.c` has `sum_of_three` from the book plus `multiply` and `max_of_two`. In the Task 2 version (commit `30ace50`) the loader called them directly. Calls follow the 32-bit cdecl convention: arguments are pushed last to first, the result comes back in `eax`, and the caller removes the arguments:

```nasm
    push dword 30
    push dword 200
    push dword 1000
    call sum_of_three
    add esp, 12
```

The kernel grew to 0xec bytes of code, plus the 4 KB (0x1000) stack in a separate section at 0x101000:

```
[Multiboot-elf, <0x100000:0xec:0x0>, <0x101000:0x0:0x1000>, shtab=0x102140, entry=0x10000c]
```

![Kernel with C code and stack](screenshots/task2_boot.png)

Each function returned the right value in `eax`: 1230 (0x4ce), 408 (0x198) and 5000 (0x1388):

```
EAX=000004ce EBX=00000050 ECX=00000000 EDX=00000460
EAX=00000198 EBX=00000050 ECX=00000000 EDX=00000140
EAX=00001388 EBX=01fa6544 ECX=00000000 EDX=00000000
```

![C function results in the CPU log](screenshots/task2_eax.png)

In the final version the loader only sets up the stack and calls `kmain`, and `kmain` calls the three functions and prints their results on screen (Task 3):

```nasm
loader:
    mov esp, kernel_stack + KERNEL_STACK_SIZE
    call kmain
.loop:
    jmp .loop
```

## Task 3: Framebuffer driver

The framebuffer is memory-mapped I/O: an 80 x 25 grid at `0x000B8000`, 2 bytes per cell. The first byte is the character, and the second is the colour, background in the high 4 bits and foreground in the low 4 bits:

```c
void fb_write_cell(unsigned int i, char c, unsigned char fg, unsigned char bg)
{
    fb[i * 2]     = c;
    fb[i * 2 + 1] = ((bg & 0x0F) << 4) | (fg & 0x0F);
}
```

The cursor is controlled through I/O ports instead. C cannot use `out`, so `io.asm` provides `outb`, reading its arguments from the stack:

```nasm
outb:
    mov al, [esp + 8]
    mov dx, [esp + 4]
    out dx, al
    ret
```

`fb_move` sends the 16-bit position in two bytes to command port `0x3D4` and data port `0x3D5`:

```c
void fb_move(unsigned short x, unsigned short y)
{
    cursor_pos = y * FB_COLS + x;
    outb(FB_COMMAND_PORT, FB_HIGH_BYTE);
    outb(FB_DATA_PORT, (cursor_pos >> 8) & 0x00FF);
    outb(FB_COMMAND_PORT, FB_LOW_BYTE);
    outb(FB_DATA_PORT, cursor_pos & 0x00FF);
}
```

The API in `drivers/framebuffer.h`:

| Function | Purpose |
|---|---|
| `fb_clear()` | blank the screen, cursor to (0, 0) |
| `fb_move(x, y)` | move the cursor to column x, row y |
| `fb_set_colour(fg)` | set the text colour |
| `fb_print(s)` | print a string, `\n` moves to the next row |
| `fb_print_int(n)` | print a signed integer |
| `fb_write_cell(i, c, fg, bg)` | write one cell |

`fb_print_int` extracts digits with `% 10` and `/ 10`, stores them last-first, then prints them in order. Negative numbers print a `-` first.

QEMU runs in curses mode so the framebuffer appears in the terminal. Curses mode cannot take Ctrl+C, so QEMU also opens a telnet monitor. csctcloud is shared and port 45454 was already in use, so I set my own port:

```make
run: os.iso
	qemu-system-i386 -display curses -monitor telnet::43360,server,nowait -serial mon:stdio -boot d -cdrom os.iso -m 32 -d cpu -D logQ.txt
```

First test: strings, colours, newline and `fb_move(30, 12)`, with the hardware cursor following the text:

![Strings, colours and cursor](screenshots/task3_text.png)

Final test kernel, `kmain.c`:

```c
fb_clear();
fb_set_colour(FB_YELLOW);
fb_print("Hello from my Tiny OS!\n\n");
fb_set_colour(FB_LIGHT_GREEN);
fb_print("sum_of_three(1000, 200, 30) = ");
fb_print_int(sum_of_three(1000, 200, 30));
...
fb_set_colour(FB_LIGHT_RED);
fb_print("\nnegative test: ");
fb_print_int(-42);
fb_move(30, 12);
fb_set_colour(FB_LIGHT_CYAN);
fb_print("Middle of the screen");
```

It shows every API function working, and the Task 2 results printed by the driver:

![Framebuffer driver test](screenshots/task3_driver.png)

## Testing

| Test | Expected | Result |
|---|---|---|
| `make clean` then `make` | builds `os.iso` with no errors | exit code 0 |
| Task 1 boot, CPU log | `EAX=cafebabe` | found |
| `sum_of_three(1000, 200, 30)` | 1230 | 1230 (log and screen) |
| `multiply(12, 34)` | 408 | 408 (log and screen) |
| `max_of_two(5000, 4000)` | 5000 | 5000 (log and screen) |
| `fb_print_int(-42)` | `-42` | `-42` |
| `fb_move(30, 12)` then print | text at column 30, row 12, cursor after it | correct |
| `fb_set_colour` | yellow, green, red, cyan text | correct |
