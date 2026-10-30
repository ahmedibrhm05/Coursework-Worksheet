OBJS = src/driver.o src/asm_io.o
LDFLAGS = -m32 -no-pie -z noexecstack

all: task1 task1_2 task2_welcome task2_sum task2_range

task1: src/task1.o $(OBJS)
	gcc $(LDFLAGS) $^ -o $@

task1_2: src/task1_2.o $(OBJS)
	gcc $(LDFLAGS) $^ -o $@

task2_welcome: src/task2_welcome.o $(OBJS)
	gcc $(LDFLAGS) $^ -o $@

task2_sum: src/task2_sum.o $(OBJS)
	gcc $(LDFLAGS) $^ -o $@

task2_range: src/task2_range.o $(OBJS)
	gcc $(LDFLAGS) $^ -o $@

src/%.o: src/%.asm
	nasm -f elf -i src/ $< -o $@

src/%.o: src/%.c
	gcc -m32 -c $< -o $@

clean:
	rm -f src/*.o task1 task1_2 task2_welcome task2_sum task2_range

.PHONY: all clean