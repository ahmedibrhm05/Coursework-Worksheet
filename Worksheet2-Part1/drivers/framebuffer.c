#include "framebuffer.h"

#define FB_ADDRESS      0x000B8000
#define FB_COLS         80
#define FB_ROWS         25

#define FB_COMMAND_PORT 0x3D4
#define FB_DATA_PORT    0x3D5
#define FB_HIGH_BYTE    14
#define FB_LOW_BYTE     15

static volatile char *fb = (volatile char *) FB_ADDRESS;
static unsigned short cursor_pos = 0;               /* 0 to 1999 */
static unsigned char colour = FB_LIGHT_GREY;        /* current text colour */

/* write one character into cell number i, with colours */
void fb_write_cell(unsigned int i, char c, unsigned char fg, unsigned char bg)
{
    fb[i * 2]     = c;
    fb[i * 2 + 1] = ((bg & 0x0F) << 4) | (fg & 0x0F);
}

/* blank every cell and put the cursor at the top-left */
void fb_clear(void)
{
    unsigned int i;
    for (i = 0; i < FB_COLS * FB_ROWS; i++)
        fb_write_cell(i, ' ', FB_LIGHT_GREY, FB_BLACK);
    fb_move(0, 0);
}

/* move the cursor to column x, row y (and the blinking cursor with it) */
void fb_move(unsigned short x, unsigned short y)
{
    cursor_pos = y * FB_COLS + x;
    outb(FB_COMMAND_PORT, FB_HIGH_BYTE);
    outb(FB_DATA_PORT, (cursor_pos >> 8) & 0x00FF);
    outb(FB_COMMAND_PORT, FB_LOW_BYTE);
    outb(FB_DATA_PORT, cursor_pos & 0x00FF);
}

/* choose the text colour for later prints */
void fb_set_colour(unsigned char fg)
{
    colour = fg;
}

/* print a string at the cursor; '\n' starts a new line */
void fb_print(const char *s)
{
    while (*s) {
        if (*s == '\n') {
            cursor_pos = (cursor_pos / FB_COLS + 1) * FB_COLS;   /* start of next row */
        } else {
            fb_write_cell(cursor_pos, *s, colour, FB_BLACK);
            cursor_pos++;
        }
        s++;
    }
    fb_move(cursor_pos % FB_COLS, cursor_pos / FB_COLS);
}