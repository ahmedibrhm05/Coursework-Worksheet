#include "terminal.h"
#include "../drivers/framebuffer.h"
#include "../drivers/keyboard.h"
#include "../drivers/hardware_interrupt_enabler.h"

#define LINE_SIZE   78
#define OS_VERSION  "TinyOS 0.2"

struct command {
    const char *name;
    const char *help;
    void (*function)(char *args);
};

static int str_equal(const char *a, const char *b)
{
    while (*a && *a == *b) {
        a++;
        b++;
    }
    return *a == *b;
}

static void cmd_help(char *args);
static void cmd_echo(char *args);
static void cmd_clear(char *args);
static void cmd_version(char *args);
static void cmd_shutdown(char *args);

static struct command commands[] = {
    { "help",     "show available commands", cmd_help },
    { "echo",     "echo [text] - display text", cmd_echo },
    { "clear",    "clear the screen", cmd_clear },
    { "version",  "show the OS version", cmd_version },
    { "shutdown", "halt the system", cmd_shutdown },
};

#define COMMAND_COUNT (int)(sizeof(commands) / sizeof(commands[0]))

static void cmd_help(char *args)
{
    int i;
    (void) args;
    fb_set_colour(FB_YELLOW);
    fb_print("Available commands:\n");
    fb_set_colour(FB_LIGHT_GREY);
    for (i = 0; i < COMMAND_COUNT; i++) {
        fb_print("  ");
        fb_print(commands[i].name);
        fb_print(" - ");
        fb_print(commands[i].help);
        fb_print("\n");
    }
}

static void cmd_echo(char *args)
{
    fb_print(args);
    fb_print("\n");
}

static void cmd_clear(char *args)
{
    (void) args;
    fb_clear();
}

static void cmd_version(char *args)
{
    (void) args;
    fb_print(OS_VERSION);
    fb_print("\n");
}

static void cmd_shutdown(char *args)
{
    (void) args;
    fb_set_colour(FB_LIGHT_RED);
    fb_print("System halted. It is now safe to close QEMU.\n");
    disable_hardware_interrupts();
    while (1)
        __asm__ volatile ("hlt");
}

static void parse(char *line, char **name, char **args)
{
    while (*line == ' ')
        line++;
    *name = line;

    while (*line && *line != ' ')
        line++;

    if (*line) {
        *line = '\0';
        line++;
        while (*line == ' ')
            line++;
    }
    *args = line;
}

static void execute(char *line)
{
    char *name;
    char *args;
    int i;

    parse(line, &name, &args);

    if (*name == '\0')
        return;

    for (i = 0; i < COMMAND_COUNT; i++) {
        if (str_equal(name, commands[i].name)) {
            commands[i].function(args);
            return;
        }
    }

    fb_set_colour(FB_LIGHT_RED);
    fb_print("Unknown command: ");
    fb_print(name);
    fb_print(" (type help)\n");
    fb_set_colour(FB_LIGHT_GREY);
}

void terminal_run(void)
{
    char line[LINE_SIZE + 1];

    while (1) {
        fb_set_colour(FB_LIGHT_GREEN);
        fb_print("myos> ");
        fb_set_colour(FB_LIGHT_GREY);
        fb_mark_input_start();

        readline(line, sizeof(line));
        execute(line);
    }
}
