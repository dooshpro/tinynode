#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>
#include "term.h"
#include <string.h>
#include <poll.h>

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
	unsigned char c;
	char buf[8];
	int n = 0;

	if (read(0, &c, 1) != 1)
		return 0;
	if (c != 27)
		return c;
	if (read(0, &c, 1) != 1)
		return 27;
	if (c != '[')
		return 0;

	// read till final byte of sequence
	while (n < 7 && read(0, &c, 1) == 1) {
		buf[n++] = c;
		if (c >= 0x40 && c <= 0x7e)
			break;
	}
	buf[n] = 0;

	if (!strcmp(buf, "A"))
		return KEY_UP;
	if (!strcmp(buf, "B"))
		return KEY_DOWN;
	if (!strcmp(buf, "C"))
		return KEY_RIGHT;
	if (!strcmp(buf, "D"))
		return KEY_LEFT;
	if (!strcmp(buf, "H") || !strcmp(buf, "1~") || !strcmp(buf, "7~"))
		return KEY_HOME;
	if (!strcmp(buf, "F") || !strcmp(buf, "4~") || !strcmp(buf, "8~"))
		return KEY_END;
	if (!strcmp(buf, "3~"))
		return KEY_DEL;
	return 0;
}

int term_key_wait(int ms)
{
	struct pollfd pf;

	pf.fd = 0;
	pf.events = POLLIN;
	if (poll(&pf, 1, ms) <= 0)
		return -1;
	return term_key();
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
	fblen = sprintf(fb, "\x1b[?2026h\x1b[?25l\x1b[2J");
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
void cursor_at(int row, int col)
{
	if (fblen > FBSIZE - 256)
		return;
	fblen += sprintf(fb + fblen, "\x1b[%d;%dH\x1b[?25h", row, col);
}

void frame_end(void)
{
	fblen += sprintf(fb + fblen, "\x1b[?2026l");
	fwrite(fb, 1, fblen, stdout);
	fflush(stdout);
}