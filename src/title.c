#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>
#include "save.h"
#include "term.h"
#include "title.h"

#define NBTN 4
#define MANUAL "docs/man.pdf"

static const char *logo[3] = {
	"██████ ██ ███  ██ ██  ██ ███  ██ ▄████▄ ████▄  ██████ ",
	"  ██   ██ ██ ▀▄██  ▀██▀  ██ ▀▄██ ██  ██ ██  ██ ██▄▄   ",
	"  ██   ██ ██   ██   ██   ██   ██ ▀████▀ ████▀  ██▄▄▄▄ ",
};

static const char *btn[NBTN] = {"PLAY", "HOW TO PLAY", "RESET PROGRESS", "QUIT"};

static char bl[48][80];
static int bn, skip;

static int ulen(const char *s)
{
	int n = 0;

	for (; *s; s++)
		if (((unsigned char)*s & 0xC0) != 0x80)
			n++;
	return n;
}

static void center(int row, int cols, const char *style, const char *text)
{
	int col = (cols - ulen(text)) / 2 + 1;

	if (col < 1)
		col = 1;
	put(row, col, "%s%s" OFF, style, text);
}

static void nap(int ms)
{
	int k;

	if (skip)
		return;
	k = term_key_wait(ms);
	if (k > 0)
		skip = 1;
}

static void show(int count)
{
	int rows, cols, i, first;

	term_size(&rows, &cols);
	first = count > rows - 1 ? count - (rows - 1) : 0;

	frame_begin();
	for (i = first; i < count; i++)
		put(1 + i - first, 2, GRN "%s" OFF, bl[i]);
	put(count - first, 2 + ulen(bl[count - 1]), GRN "_" OFF);
	frame_end();
}

static void line(const char *text, int ms)
{
	if (skip)
		return;
	snprintf(bl[bn], sizeof(bl[bn]), "%s", text);
	bn++;
	show(bn);
	nap(ms);
}

static void status(const char *label, const char *res, int ms)
{
	char buf[80];
	int i, w;

	w = snprintf(buf, sizeof(buf), "%s ", label);
	for (i = w; i < 46; i++)
		buf[i] = '.';
	buf[46] = 0;
	snprintf(buf + 46, sizeof(buf) - 46, " %s", res);
	line(buf, ms);
}

static void memtest(void)
{
	int kb;

	for (kb = 0; kb <= 640 && !skip; kb += 32) {
		snprintf(bl[bn], sizeof(bl[bn]), "MEMORY TEST  %3dK", kb);
		show(bn + 1);
		nap(20);
	}
	status("MEMORY TEST  640K", "OK", 250);
}

void boot_run(int npuzzles)
{
	char buf[40];

	if (getenv("TINYNODE_NOBOOT"))
		return;
	bn = 0;
	skip = 0;

	line("TINYNODE BIOS V1.0     (C) 1989 TINY SYSTEMS", 500);
	line("", 100);
	status("CPU   TN-100 @ 0.05 MHZ", "OK", 300);
	memtest();
	status("NODE GRID  4 X 3", "OK", 250);
	status("NODE MEMORY  15 LINES X 18 COLUMNS", "OK", 250);
	line("", 150);
	line("LOADING DRIVERS...", 300);
	status("  ACC    ACCUMULATOR REGISTER", "[ OK ]", 200);
	status("  BAK    BACKUP REGISTER", "[ OK ]", 200);
	status("  PORT   UP DOWN LEFT RIGHT ANY LAST", "[ OK ]", 250);
	status("  TICK   PLAN / MATCH / COMMIT", "[ OK ]", 250);
	status("  TERM   RAW MODE, ANSI", "[ OK ]", 200);
	line("", 150);
	snprintf(buf, sizeof(buf), "%d FOUND", npuzzles);
	status("MOUNTING ./PUZZLES", buf, 300);
	status("READING SAVE DATA", "OK", 250);
	line("", 200);
	line("ALL SYSTEMS NOMINAL", 300);
	line("STARTING TINYNODE", 500);
	nap(500);
}

static void button(int row, int cols, const char *label, int sel)
{
	char buf[32];
	int w = 20, left = (w - (int)strlen(label)) / 2;

	snprintf(buf, sizeof(buf), "%*s%-*s", left, "", w - left, label);
	put(row, (cols - w) / 2 + 1, "%s%s" OFF, sel ? REV : "", buf);
}

static void draw_title(int sel, int rows, int cols, const char *msg)
{
	int top = (rows - 14) / 2 + 1;
	int i;

	frame_begin();
	for (i = 0; i < 3; i++)
		center(top + i, cols, BOLD GRN, logo[i]);
	center(top + 4, cols, DIM, "a tiny assembly puzzle game for your terminal");
	for (i = 0; i < NBTN; i++)
		button(top + 7 + i * 2, cols, btn[i], i == sel);
	if (msg[0])
		center(top + 15, cols, DIM, msg);
	center(rows, cols, DIM, "up/down: choose   enter: select");
	frame_end();
}

static int launch(const char *path)
{
	pid_t pid = fork();
	int fd, i, st;

	if (pid < 0)
		return -1;
	if (pid == 0) {
		fd = open("/dev/null", O_RDWR);
		dup2(fd, 0);
		dup2(fd, 1);
		dup2(fd, 2);
		setsid();
		execlp("xdg-open", "xdg-open", path, (char *)NULL);
		_exit(127);
	}

	for (i = 0; i < 15; i++) {
		if (waitpid(pid, &st, WNOHANG) == pid)
			return (WIFEXITED(st) && WEXITSTATUS(st) == 0) ? 0 : -1;
		usleep(100000);
	}
	return 0;
}

static void open_manual(char *msg, int size)
{
	if (access(MANUAL, R_OK) != 0)
		snprintf(msg, size, "manual not found: %s", MANUAL);
	else if (launch(MANUAL) == 0)
		snprintf(msg, size, "opening the manual...");
	else
		snprintf(msg, size, "no viewer found, the manual is at %s", MANUAL);
}

static void reset_progress(char *msg, int size)
{
	int k, rows, cols, n;

	term_size(&rows, &cols);
	frame_begin();
	center(rows / 2 - 1, cols, BOLD RED, "delete ALL saved code and best scores?");
	center(rows / 2 + 1, cols, "", "y: yes, delete everything     any other key: cancel");
	frame_end();
	do {
		k = term_key_wait(-1);
	} while (k <= 0);

	if (k == 'y') {
		n = save_wipe();
		snprintf(msg, size, "%d save file%s deleted", n, n == 1 ? "" : "s");
	} else {
		snprintf(msg, size, "cancelled");
	}
}

int title_run(void)
{
	char msg[80] = "";
	int sel = 0, k, rows, cols;

	for (;;) {
		term_size(&rows, &cols);
		draw_title(sel, rows, cols, msg);

		k = term_key_wait(-1);
		if (k <= 0)
			continue;
		msg[0] = 0;

		switch (k) {
		case KEY_UP:
		case 'k':
			sel = (sel + NBTN - 1) % NBTN;
			break;
		case KEY_DOWN:
		case 'j':
			sel = (sel + 1) % NBTN;
			break;
		case 'p':
			return TITLE_PLAY;
		case 'q':
		case 3:
			return TITLE_QUIT;
		case 13:
			if (sel == 0)
				return TITLE_PLAY;
			if (sel == 1)
				open_manual(msg, sizeof(msg));
			if (sel == 2)
				reset_progress(msg, sizeof(msg));
			if (sel == 3)
				return TITLE_QUIT;
			break;
		}
	}
}