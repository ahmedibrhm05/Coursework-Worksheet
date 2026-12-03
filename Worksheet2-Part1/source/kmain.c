#include "../drivers/framebuffer.h"

int sum_of_three(int a, int b, int c);
int multiply(int a, int b);
int max_of_two(int a, int b);

void kmain(void)
{
    fb_clear();

    fb_set_colour(FB_YELLOW);
    fb_print("Hello from my Tiny OS!\n\n");

    fb_set_colour(FB_LIGHT_GREEN);
    fb_print("sum_of_three(1000, 200, 30) = ");
    fb_print_int(sum_of_three(1000, 200, 30));

    fb_print("\nmultiply(12, 34) = ");
    fb_print_int(multiply(12, 34));

    fb_print("\nmax_of_two(5000, 4000) = ");
    fb_print_int(max_of_two(5000, 4000));

    fb_set_colour(FB_LIGHT_RED);
    fb_print("\nnegative test: ");
    fb_print_int(-42);

    fb_move(30, 12);
    fb_set_colour(FB_LIGHT_CYAN);
    fb_print("Middle of the screen");
}
