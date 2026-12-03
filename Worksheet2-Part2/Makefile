.RECIPEPREFIX = >

AS = nasm
LD = ld
CC = gcc
ASFLAGS = -f elf
LDFLAGS = -T source/link.ld -melf_i386
CFLAGS = -m32 -ffreestanding -nostdlib -nostdinc -fno-builtin -fno-stack-protector -fno-pie -fno-pic -nostartfiles -nodefaultlibs -Wall -Wextra -Werror -c

OBJECTS = source/loader.o source/kmain.o source/terminal.o drivers/io.o drivers/framebuffer.o drivers/pic.o drivers/interrupts.o drivers/interrupt_asm.o drivers/interrupt_handlers.o drivers/hardware_interrupt_enabler.o drivers/keyboard.o

all: os.iso

kernel.elf: $(OBJECTS) source/link.ld
> $(LD) $(LDFLAGS) $(OBJECTS) -o kernel.elf

os.iso: kernel.elf iso/boot/grub/menu.lst
> mkdir -p iso/boot/grub
> cp kernel.elf iso/boot/kernel.elf
> cp /opt/os/stage2_eltorito iso/boot/grub/stage2_eltorito
> genisoimage -R -b boot/grub/stage2_eltorito -no-emul-boot -boot-load-size 4 -A os -input-charset utf8 -quiet -boot-info-table -o os.iso iso

run: os.iso
> qemu-system-i386 -display curses -monitor telnet::43360,server,nowait -boot d -cdrom os.iso -m 32 -no-reboot -no-shutdown

source/%.o: source/%.asm
> $(AS) $(ASFLAGS) $< -o $@

source/%.o: source/%.c
> $(CC) $(CFLAGS) $< -o $@

drivers/%.o: drivers/%.asm
> $(AS) $(ASFLAGS) $< -o $@

drivers/%.o: drivers/%.c
> $(CC) $(CFLAGS) $< -o $@

clean:
> rm -f source/*.o drivers/*.o kernel.elf os.iso logQ.txt iso/boot/kernel.elf iso/boot/grub/stage2_eltorito

.PHONY: all run clean
