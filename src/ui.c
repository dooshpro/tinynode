#include <stdio.h>
#include <string.h>
#include "term.h"
#include "ui.h"

#define HLINE "──────────"
#define WLINE HLINE HLINE

static const char *dirs[] = {"UP", "DOWN", "LEFT", "RIGHT"};

static const char *state_name(Node *n)
{
	if (n->state == S_RWAIT && !n->got)
		return "WAIT RD";
	if (n->state == S_WWAIT && !n->sent)
		return "WAIT WR";
	if (n->state == S_IDLE)
		return "IDLE";
	return "RUN";
}

static void draw_title(Machine *m, Puzzle *p)
{
	int st = mach_status(m);
	const char *s = "RUNNING";

	if (st == ST_SOLVED)
		s = GRN "SOLVED" OFF;
	else if (st == ST_FAILED)
		s = RED "FAILED" OFF;
	put(1, 2, BOLD "%s" OFF "   %dx%d   cycle %d   %s",
		p->name, m->w, m->h, m->cycles, s);
}

static void draw_node(Ui *u, Machine *m, int x, int y)
{
	Node *n = mach_at(m, x, y);
	int r = 4 + y * 6;
	int c = 2 + x * 13;
	const char *b = (x == u->sx && y == u->sy) ? BOLD YEL : "";

	put(r, c, "%s┌" HLINE "┐" OFF, b);
	put(r + 1, c, "%s│" OFF "ACC %4d  %s│" OFF, b, n->acc, b);
	put(r + 2, c, "%s│" OFF "BAK %4d  %s│" OFF, b, n->bak, b);
	put(r + 3, c, "%s│" OFF "%-10s%s│" OFF, b, state_name(n), b);
	put(r + 4, c, "%s└" HLINE "┘" OFF, b);
}

static void draw_io(Machine *m)
{
	Node *io;
	int i, col;

	for (i = 0; i < m->nio; i++) {
		io = &m->io[i];
		if (io->kind == K_IN) {
			col = 2 + (int)((io->nb[D_DOWN] - m->nodes) % m->w) * 13;
			if (io->pos < io->ndata)
				put(3, col, "in %d/%d v%d", io->pos, io->ndata,
					io->data[io->pos]);
			else
				put(3, col, "in %d/%d", io->pos, io->ndata);
		} else {
			col = 2 + (int)((io->nb[D_UP] - m->nodes) % m->w) * 13;
			put(3 + m->h * 6, col, "out %d/%d%s", io->pos, io->ndata,
				io->bad ? RED " BAD" OFF : "");
		}
	}
}

static void draw_panel(Ui *u, Machine *m)
{
	int idx = u->sy * m->w + u->sx;
	Node *n = &m->nodes[idx];
	char *p = m->text[idx];
	char *nl, *next;
	char line[24];
	int i, len, mark;

	put(2, 56, BOLD "node %d,%d" OFF, u->sx, u->sy);
	put(3, 56, "┌" WLINE "┐");
	for (i = 1; i <= MAX_LINES; i++) {
		nl = strchr(p, '\n');
		len = nl ? (int)(nl - p) : (int)strlen(p);
		next = nl ? nl + 1 : p + len;
		if (len > 0 && p[len - 1] == '\r')
			len--;
		if (len > 19)
			len = 19;
		memcpy(line, p, len);
		line[len] = 0;
		p = next;

		mark = n->prog.count > 0 && n->prog.code[n->pc].line == i;
		put(3 + i, 56, "│%s%c%-19s" OFF "│", mark ? BOLD GRN : "",
			mark ? '>' : ' ', line);
	}
	put(4 + MAX_LINES, 56, "└" WLINE "┘");
	put(20, 56, "ACC %4d   BAK %4d", n->acc, n->bak);
	put(21, 56, "LAST %-5s  PC %d", n->last < 0 ? "NONE" : dirs[n->last], n->pc);
}

static void draw_error(Machine *m)
{
	Node *n;
	int i;

	if (mach_status(m) != ST_FAILED)
		return;
	for (i = 0; i < m->nio; i++) {
		n = &m->io[i];
		if (n->kind != K_OUT || !n->bad)
			continue;
		if (n->badat < n->ndata)
			put(22, 2, RED "wrong output #%d: expected %d, got %d" OFF,
				n->badat + 1, n->data[n->badat], n->badgot);
		else
			put(22, 2, RED "wrong output: too many values, got %d" OFF,
				n->badgot);
		return;
	}
}

void ui_draw(Ui *u, Machine *m, Puzzle *p)
{
	int x, y;

	frame_begin();
	draw_title(m, p);
	draw_io(m);
	for (y = 0; y < m->h; y++)
		for (x = 0; x < m->w; x++)
			draw_node(u, m, x, y);
	draw_panel(u, m);
	draw_error(m);
	put(23, 2, DIM "arrows/hjkl: select   s: step   r: reset   q: quit" OFF);
	frame_end();
}

int ui_run(Machine *m, Puzzle *p)
{
	Ui u;
	int k, rows, cols;

	term_size(&rows, &cols);
	if (rows < 24 || cols < 80) {
		printf("terminal too small, need 80x24 (have %dx%d)\n", cols, rows);
		return 1;
	}
	if (term_open() < 0) {
		printf("not a terminal\n");
		return 1;
	}

	memset(&u, 0, sizeof(u));
	for (;;) {
		ui_draw(&u, m, p);
		k = 0;
		while (!k)
			k = term_key();
		if (k == 'q' || k == 3)
			break;

		switch (k) {
		case KEY_LEFT:
		case 'h':
			if (u.sx > 0)
				u.sx--;
			break;
		case KEY_RIGHT:
		case 'l':
			if (u.sx < m->w - 1)
				u.sx++;
			break;
		case KEY_UP:
		case 'k':
			if (u.sy > 0)
				u.sy--;
			break;
		case KEY_DOWN:
		case 'j':
			if (u.sy < m->h - 1)
				u.sy++;
			break;
		case 's':
			mach_tick(m);
			break;
		case 'r':
			mach_reset(m);
			break;
		}
	}
	term_close();
	return 0;
}




//index of neighbor in nodes[] 
//mod width is its column