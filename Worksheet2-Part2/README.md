# Worksheet 2 Part 2: Inputs & Interrupts

This builds on the Part 1 kernel (GRUB loader, C via a stack, framebuffer driver). It adds keyboard input through hardware interrupts, an input buffer API, and a small shell-style terminal. Built on csctcloud with `nasm`, `gcc -m32`, `ld` and `genisoimage`, and run in QEMU.

```
Worksheet2-Part2/
  Makefile, .gitignore
  source/    loader.asm, link.ld, kmain.c, terminal.c, terminal.h
  drivers/   types.h, io.asm, io.h, framebuffer.c, framebuffer.h,
             pic.c, pic.h, interrupts.c, interrupts.h,
             interrupt_asm.asm, interrupt_handlers.asm,
             hardware_interrupt_enabler.asm, hardware_interrupt_enabler.h,
             keyboard.c, keyboard.h
  iso/boot/grub/menu.lst
```

`make` builds `os.iso`, `make run` boots it in QEMU (curses display), and `make clean` removes the build output.

![Clean build](screenshots/build.png)

When it boots, `kmain` clears the screen, installs the IDT, enables interrupts and starts the terminal:

```c
void kmain(void)
{
    fb_clear();
    fb_set_colour(FB_YELLOW);
    fb_print("Welcome to my Tiny OS - type help for commands\n\n");
    fb_set_colour(FB_LIGHT_GREY);

    interrupts_install_idt();
    enable_hardware_interrupts();

    terminal_run();
}
```

![Boot](screenshots/boot.png)

## Task 1: Display keyboard input

### Reading from I/O ports

Part 1 could only write to ports (`outb`). The keyboard needs reading, so `io.asm` gains `inb`. The port number is the first argument on the stack, and the byte read is returned in `al`:

```nasm
inb:
    mov dx, [esp + 4]
    in  al, dx
    ret
```

### The PIC

The keyboard is wired to IRQ1 on the master Programmable Interrupt Controller. By default IRQs 0-7 use interrupt numbers 0x08-0x0F, which clash with CPU exceptions, so `pic_remap` moves them to 0x20-0x2F. That makes the keyboard (IRQ1) interrupt 33. `pic.c` was not given in the worksheet, so I wrote it from the ICW constants in `pic.h`. After remapping, every IRQ except the keyboard is masked (`0xFD` on the master, `0xFF` on the slave), so a timer interrupt with no IDT entry cannot crash the OS:

```c
outb(PIC_1_DATA, offset1);      /* ICW2: new interrupt numbers */
outb(PIC_2_DATA, offset2);
...
outb(PIC_1_DATA, 0xFD);         /* only IRQ1 (keyboard) enabled */
outb(PIC_2_DATA, 0xFF);
```

At the end of each interrupt the handler must send `0x20` (end of interrupt) back to the PIC with `pic_acknowledge`, or no further keyboard interrupts arrive.

### The IDT

The Interrupt Descriptor Table tells the CPU where to jump for each interrupt. Entry 33 points at `interrupt_handler_33`, with code segment `0x08`, present, ring 0, 32-bit interrupt gate (`0x8E`). `load_idt` passes the table's size and address to the `lidt` instruction:

```c
interrupts_init_descriptor(INTERRUPTS_KEYBOARD, (u32int) interrupt_handler_33);

idt.address = (u32int) &idt_descriptors;
idt.size = sizeof(struct IDTDescriptor) * INTERRUPTS_DESCRIPTOR_COUNT - 1;
load_idt((u32int) &idt);
```

`interrupt_asm.asm` uses a NASM macro to generate `interrupt_handler_33`. It pushes a dummy error code and the interrupt number, then the common handler saves all registers, calls the C `interrupt_handler`, restores the registers, removes the two pushed values and returns with `iret`:

```nasm
common_interrupt_handler:
    push eax
    ...
    push edi
    call interrupt_handler
    pop edi
    ...
    pop eax
    add esp, 8
    iret
```

The worksheet's `cpu_state` listed the registers as `eax` first, but `edi` is pushed last so it is at the lowest address. I reordered the struct to `edi, esi, ebp, edx, ecx, ebx, eax` so it matches the stack.

### The keyboard handler

On interrupt 33 the handler reads every waiting scan code (bit 0 of status port `0x64` means data is ready) from port `0x60`. Key releases have bit 7 set and are ignored. The scan code is converted to ASCII, and Backspace, Enter and normal characters are handled separately:

```c
case INTERRUPTS_KEYBOARD:
    while (inb(0x64) & 1) {
        input = keyboard_read_scan_code();
        if (!(input & 0x80) && input <= KEYBOARD_MAX_ASCII) {
            ascii = keyboard_scan_code_to_ascii(input);
            if (ascii == '\b') {
                fb_backspace();
                keyboard_buffer_put('\b');
            } else if (ascii == '\n') {
                fb_newline();
                keyboard_buffer_put('\n');
            } else if (ascii != 0) {
                fb_write_char(ascii);
                keyboard_buffer_put(ascii);
            }
        }
    }
    pic_acknowledge(interrupt);
    break;
```

To support this, the framebuffer driver gained `fb_write_char`, `fb_newline`, `fb_backspace` and scrolling. `fb_mark_input_start` records where the prompt ends, so Backspace can never delete the prompt.

Typing `abcdef` then pressing Backspace three times leaves `abc`:

![Typing and backspace](screenshots/typing.png)

## Task 2: Input buffer API

The interrupt handler and the rest of the OS run at different times, so key presses are stored in a 256-byte circular buffer. The handler adds at `buffer_head`, and `getc` removes from `buffer_tail`. Both indexes wrap with `% INPUT_BUFFER_SIZE`. When the buffer is full, new keys are dropped instead of overwriting unread ones:

```c
void keyboard_buffer_put(char c)
{
    u32int next = (buffer_head + 1) % INPUT_BUFFER_SIZE;
    if (next == buffer_tail)
        return;                 /* full */
    input_buffer[buffer_head] = c;
    buffer_head = next;
}
```

`getc` returns one character, or 0 if the buffer is empty. It disables interrupts while it reads, so the handler cannot change the buffer halfway through. The variables are `volatile` because an interrupt can change them at any time:

```c
char getc(void)
{
    char c = 0;
    disable_hardware_interrupts();
    if (buffer_tail != buffer_head) {
        c = input_buffer[buffer_tail];
        buffer_tail = (buffer_tail + 1) % INPUT_BUFFER_SIZE;
    }
    enable_hardware_interrupts();
    return c;
}
```

`readline` builds a line from `getc` until Enter. When the buffer is empty it runs `hlt`, which sleeps the CPU until the next interrupt instead of busy-waiting. Backspace removes the last stored character, and the line never goes past `size - 1` characters, so there is always room for the `'\0'`:

```c
while (1) {
    c = getc();
    if (c == 0) {
        __asm__ volatile ("hlt");
        continue;
    }
    if (c == '\n')
        break;
    if (c == '\b') {
        if (len > 0)
            len--;
    } else if (len < size - 1) {
        buffer[len++] = c;
    }
}
buffer[len] = '\0';
```

The terminal in Task 3 reads every command through `readline`, so each screenshot below also shows the buffer working.

## Task 3: Terminal

`terminal_run` prints a `myos>` prompt, reads a line, and runs it, forever. Commands are stored in a table of `struct command`, each with a name, a help line and a function pointer:

```c
struct command {
    const char *name;
    const char *help;
    void (*function)(char *args);
};

static struct command commands[] = {
    { "help",     "show available commands",    cmd_help },
    { "echo",     "echo [text] - display text", cmd_echo },
    { "clear",    "clear the screen",           cmd_clear },
    { "version",  "show the OS version",        cmd_version },
    { "shutdown", "halt the system",            cmd_shutdown },
};
```

`parse` skips leading spaces, ends the first word with a `'\0'` to get the command name, and points `args` at the rest of the line. `execute` looks the name up in the table with my own `str_equal`, since there is no C library. Empty input is ignored, and unknown commands print an error in red.

`help`, then `echo hello`:

![help and echo](screenshots/help_echo.png)

An unknown command:

![Unknown command](screenshots/unknown.png)

`clear` empties the screen and gives a fresh prompt:

![clear](screenshots/clear.png)

`shutdown` turns interrupts off with `cli` and loops on `hlt`, so the system stops and typing has no effect:

![shutdown](screenshots/shutdown.png)

## Running on the shared server

The worksheet's QEMU command uses monitor port 45454, which was already taken by another student on csctcloud. I used my own port (43360). I also removed the `-serial stdio` option, because in curses mode it can compete with the display for keyboard input, and added `-no-reboot` so a crash stops QEMU instead of rebooting in a loop:

```make
run: os.iso
> qemu-system-i386 -display curses -monitor telnet::43360,server,nowait -boot d -cdrom os.iso -m 32 -no-reboot -no-shutdown
```

The Makefile uses `.RECIPEPREFIX = >` instead of tabs, so recipe lines survive being pasted into a terminal.

## Testing

| Test | Expected | Result |
|---|---|---|
| `make clean` then `make` | builds `os.iso` with no errors | pass |
| boot | welcome message and `myos>` prompt | pass |
| type `abcdef`, Backspace x3 | `abc` left on screen | pass |
| Backspace at the empty prompt | prompt is not deleted | pass |
| `help` | lists 5 commands | pass |
| `echo hello` | prints `hello` | pass |
| `version` | prints `TinyOS 0.2` | pass |
| `banana` | red unknown-command message | pass |
| Enter on empty line | new prompt, no error | pass |
| `clear` | screen cleared | pass |
| `shutdown` | "System halted", keys ignored | pass |
