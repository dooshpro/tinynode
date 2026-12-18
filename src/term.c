#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>
#include "term.h"

#define FBSIZE 65536

static struct termios orig;
static int is_raw;
static char fb[FBSIZE];
static int fblen;

void term_close(void)
{
        if (!is_raw)
                return; 
        fputs("\x1b[?25h\x1b[?1049l", stdout);
        fflush(stdout);
        tcsetattr(0, TCSAFLUSH, &orig);
        is_raw = 0;
}

int term_open(void)
{
        struct termios t; 
        
        if (!isatty(0) || !isatty(1))
                return -1;
        
        tcgetattr(0, &orig);
        t = orig; 
        t.c_iflag &= ~(BRKINT | ICRNL | INPCK | ISTRIP | IXON);
        t.c_lflag &= ~(ECHO | ICANON | IEXTEN | ISIG);
        t.c_cc[VMIN] = 0;
        t.c_cc[VTIME] = 1; 
        tcsetattr(0, TCSAFLUSH, &t);

        fputs("\x1b[?1049h\x1b[?25l", stdout);
        fflush(stdout);
        is_raw = 1;
        atexit(term_close);
        return 0;
}

int term_key(void)
{
        unsigned char c, seq[2]; 

        if (read(0, &c, 1) != 1)
                return 0;
        if (c != 27)
                return c; 
        if (read(0, &seq[0], 1) != 1 || read(0, &seq[1], 1) != 1)
                return 27;
        if (seq[0] == '[') {
                switch (seq[1]) {
                case 'A': return KEY_UP;
		case 'B': return KEY_DOWN;
		case 'C': return KEY_RIGHT;
		case 'D': return KEY_LEFT;
                }
        }
        return 27;
}

void term_size(int *rows, int *cols)
{
        struct winsize ws;

        if (ioctl(1, TIOCGWINSZ, &ws) < 0 || ws.ws_col == 0) {
                *rows = 24; 
                *cols = 80;
                return;
        }
        *rows = ws.ws_row;
        *cols = ws.ws_col;
}

void frame_begin(void)
{
        fblen = sprintf(fb, "\x1b[2J");
}

void put(int row, int col, const char *fmt, ...)
{
        va_list ap;
        int n;

        if (fblen > FBSIZE - 256)
                return; 
        fblen += sprintf(fb + fblen, "\x1b[%d;%dH", row, col);
        va_start(ap, fmt);
        n = vsnprintf(fb + fblen, FBSIZE - fblen, fmt, ap);
        va_end(ap);
        if (n > 0)
                fblen += n < FBSIZE - fblen ? n : FBSIZE - fblen - 1;
}

void frame_end(void)
{
        fwrite(fb, 1, fblen, stdout);
        fflush(stdout);
}