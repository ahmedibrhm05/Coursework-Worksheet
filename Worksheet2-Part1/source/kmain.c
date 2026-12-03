#include "../drivers/framebuffer.h"

void kmain(void)
{
    fb_clear();
    fb_set_colour(FB_YELLOW);
    fb_print("Hello from my Tiny OS!\n");
    fb_set_colour(FB_LIGHT_GREEN);
    fb_print("Line two, in green.\n");
    fb_move(30, 12);
    fb_set_colour(FB_LIGHT_CYAN);
    fb_print("Middle of the screen");
}