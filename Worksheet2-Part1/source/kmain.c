void kmain(void)
{
    volatile char *fb = (volatile char *) 0x000B8000;
    int i;

    /* clear the screen: 80 x 25 cells, 2 bytes each */
    for (i = 0; i < 80 * 25; i++) {
        fb[i * 2]     = ' ';     /* the character */
        fb[i * 2 + 1] = 0x07;    /* light grey on black */
    }

    fb[0] = 'A';                 /* top-left cell */
    fb[1] = 0x0F;                /* white on black */
}