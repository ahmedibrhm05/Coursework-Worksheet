AS = nasm
LD = ld
ASFLAGS = -f elf
LDFLAGS = -T source/link.ld -melf_i386
CC = gcc
CFLAGS = -m32 -ffreestanding -nostdlib -nostdinc -fno-builtin -fno-stack-protector -fno-pie -fno-pic -nostartfiles -nodefaultlibs -Wall -Wextra -Werror -c
OBJECTS = source/loader.o source/functions.o source/kmain.o drivers/framebuffer.o drivers/io.o

all: os.iso

kernel.elf: $(OBJECTS) source/link.ld
	$(LD) $(LDFLAGS) $(OBJECTS) -o kernel.elf

os.iso: kernel.elf iso/boot/grub/menu.lst
	mkdir -p iso/boot/grub
	cp kernel.elf iso/boot/kernel.elf
	cp /opt/os/stage2_eltorito iso/boot/grub/stage2_eltorito
	genisoimage -R \
	    -b boot/grub/stage2_eltorito \
	    -no-emul-boot \
	    -boot-load-size 4 \
	    -A os \
	    -input-charset utf8 \
	    -quiet \
	    -boot-info-table \
	    -o os.iso \
	    iso

run: os.iso
	qemu-system-i386 -display curses -monitor telnet::45454,server,nowait -serial mon:stdio -boot d -cdrom os.iso -m 32 -d cpu -D logQ.txt

source/%.o: source/%.asm
	$(AS) $(ASFLAGS) $< -o $@

source/%.o: source/%.c
	$(CC) $(CFLAGS) $< -o $@
drivers/%.o: drivers/%.asm
	$(AS) $(ASFLAGS) $< -o $@

drivers/%.o: drivers/%.c
	$(CC) $(CFLAGS) $< -o $@
clean:
		rm -f source/*.o drivers/*.o kernel.elf os.iso logQ.txt iso/boot/kernel.elf iso/boot/grub/stage2_eltorito

.PHONY: all run clean