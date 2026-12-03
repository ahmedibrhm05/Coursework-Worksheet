#include "framebuffer.h"
#include "io.h"

#define FB_ADDRESS      0x000B8000
#define FB_COLS         80
#define FB_ROWS         25
#define FB_CELLS        (FB_COLS * FB_ROWS)

#define FB_COMMAND_PORT 0x3D4
#define FB_DATA_PORT    0x3D5
#define FB_HIGH_BYTE    14
#define FB_LOW_BYTE     15

static volatile char *fb = (volatile char *) FB_ADDRESS;
static unsigned short cursor_pos = 0;
static unsigned short input_start = 0;
static unsigned char colour = FB_LIGHT_GREY;

void fb_write_cell(unsigned int i, char c, unsigned char fg, unsigned char bg)
{
    fb[i * 2]     = c;
    fb[i * 2 + 1] = ((bg & 0x0F) << 4) | (fg & 0x0F);
}

static void fb_update_cursor(void)
{
    outb(FB_COMMAND_PORT, FB_HIGH_BYTE);
    outb(FB_DATA_PORT, (cursor_pos >> 8) & 0x00FF);
    outb(FB_COMMAND_PORT, FB_LOW_BYTE);
    outb(FB_DATA_PORT, cursor_pos & 0x00FF);
}

static void fb_scroll(void)
{
    unsigned int i;
    for (i = 0; i < FB_CELLS - FB_COLS; i++) {
        fb[i * 2]     = fb[(i + FB_COLS) * 2];
        fb[i * 2 + 1] = fb[(i + FB_COLS) * 2 + 1];
    }
    for (i = FB_CELLS - FB_COLS; i < FB_CELLS; i++)
        fb_write_cell(i, ' ', FB_LIGHT_GREY, FB_BLACK);

    cursor_pos -= FB_COLS;
    if (input_start >= FB_COLS)
        input_start -= FB_COLS;
    else
        input_start = 0;
}

void fb_clear(void)
{
    unsigned int i;
    for (i = 0; i < FB_CELLS; i++)
        fb_write_cell(i, ' ', FB_LIGHT_GREY, FB_BLACK);
    input_start = 0;
    fb_move(0, 0);
}

void fb_move(unsigned short x, unsigned short y)
{
    cursor_pos = y * FB_COLS + x;
    fb_update_cursor();
}

void fb_set_colour(unsigned char fg)
{
    colour = fg;
}

void fb_newline(void)
{
    cursor_pos = (cursor_pos / FB_COLS + 1) * FB_COLS;
    if (cursor_pos >= FB_CELLS)
        fb_scroll();
    fb_update_cursor();
}

void fb_write_char(char c)
{
    if (c == '\n') {
        fb_newline();
        return;
    }
    fb_write_cell(cursor_pos, c, colour, FB_BLACK);
    cursor_pos++;
    if (cursor_pos >= FB_CELLS)
        fb_scroll();
    fb_update_cursor();
}

void fb_backspace(void)
{
    if (cursor_pos <= input_start)
        return;
    cursor_pos--;
    fb_write_cell(cursor_pos, ' ', colour, FB_BLACK);
    fb_update_cursor();
}

void fb_mark_input_start(void)
{
    input_start = cursor_pos;
}

void fb_print(const char *s)
{
    while (*s)
        fb_write_char(*s++);
}

void fb_print_int(int n)
{
    char digits[12];
    int count = 0;
    unsigned int u;

    if (n < 0) {
        fb_write_char('-');
        u = (unsigned int)(-(n + 1)) + 1;
    } else {
        u = n;
    }

    if (u == 0) {
        fb_write_char('0');
        return;
    }

    while (u > 0) {
        digits[count++] = '0' + (u % 10);
        u /= 10;
    }

    while (count > 0)
        fb_write_char(digits[--count]);
}
