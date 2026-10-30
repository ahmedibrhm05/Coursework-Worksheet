# Worksheet 1: An echo of Assembler

All programs are 32-bit x86 assembly (NASM) linked with a small C driver (`driver.c`), built on csctcloud.uwe.ac.uk.

## Task 1: First assembler programs

### Program 1: adding two integers (`task1.asm`)

Two integers are stored in the `.data` segment and added using the `eax` register, then printed with `print_int`.

```nasm
mov eax, [a]      ; load the value of a
add eax, [b]      ; add the value of b
call print_int    ; print what is in eax
```

The square brackets mean "the value stored at this address". `driver.c` provides `main`, which calls `asm_main`.

![task1 output](screenshots/task1.png)

### Program 2: reading and adding two numbers (`task1_2.asm`)

Asks for two integers with `read_int`, stores them in `.bss` variables, adds them and prints the result with the message strings.

```nasm
mov eax, msg1          ; a pointer to the string
call print_string
call read_int          ; result comes back in eax
mov [integer1], eax    ; store the value in memory
```

`mov eax, msg1` loads an address (a pointer) while `mov eax, [integer1]` loads a value.

![task1_2 output](screenshots/task1_2.png)

## Task 2: Loops and conditionals

### Welcome message (`task2_welcome.asm`)

Reads a name one character at a time until Enter (10), then reads a number and only accepts values above 50 and below 100.

```nasm
cmp ecx, 50
jle bad          ; 50 or less: error
cmp ecx, 100
jge bad          ; 100 or more: error
```

The message is printed in a loop: `dec ecx` then `jnz print_loop` repeats until the counter reaches 0.

Valid run (51):

![valid run](screenshots/welcome_valid.png)

Error run (100):

![error run](screenshots/welcome_error.png)

### Array sum (`task2_sum.asm`)

An array of 100 four-byte values is filled with 1 to 100, then summed. Result: 5050.

```nasm
mov [array + ecx*4], eax   ; each item is 4 bytes, so index * 4
```

![sum output](screenshots/sum.png)

### Range sum (`task2_range.asm`)

Extends the array sum by asking for a start and end, checking `start >= 1`, `end <= 100` and `start <= end`, then summing only that range. The loop starts at index `start - 1` because arrays begin at 0.

Valid range (10 to 20):

![valid range](screenshots/range_valid.png)

Invalid range (20 to 10):

![invalid range](screenshots/range_error.png)

## Task 3: Makefile

The `Makefile` builds all five programs with `make`. `all` is the first rule so it is the default.

```make
task1: src/task1.o $(OBJS)
	gcc $(LDFLAGS) $^ -o $@

src/%.o: src/%.asm
	nasm -f elf -i src/ $< -o $@
```

`$^` is all the prerequisites and `$@` is the target. The pattern rule builds any `.o` from the matching `.asm`. Running `make` again only rebuilds files that changed, and `make clean` removes the build files. `-m32` is needed because the machine is 64-bit but the programs are 32-bit.

![make output](screenshots/make.png)

## Testing

| Program | Input | Result |
|---|---|---|
| task2_welcome | 51 | welcome printed 51 times |
| task2_welcome | 100 | error message |
| task2_sum | n/a | Sum = 5050 |
| task2_range | 10 to 20 | Sum = 165 |
| task2_range | 20 to 10 | error |
