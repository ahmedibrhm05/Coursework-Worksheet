#include "../drivers/framebuffer.h"
#include "../drivers/interrupts.h"
#include "../drivers/hardware_interrupt_enabler.h"
#include "terminal.h"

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
