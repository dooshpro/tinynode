#include <stdio.h>
#include <string.h>
#include "term.h"
#include "ui.h"
#include <time.h>

#define HLINE "──────────"
#define WLINE HLINE HLINE
#define NSPEEDS 5

static const char *dirs[] = {"UP", "DOWN", "LEFT", "RIGHT"};
static const int speeds[NSPEEDS] = {500, 250, 100, 50, 20};

static long now_ms(void)
{
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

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

static void draw_title(Ui *u, Machine *m, Puzzle *p)
{
	int st = mach_status(m);
	const char *s = "unsolved";

	if (st == ST_SOLVED)
		s = GRN "SOLVED" OFF;
	else if (st == ST_FAILED)
		s = RED "FAILED" OFF;
	put(1, 2, BOLD "%s" OFF "  %dx%d  cycle %d  %s  %s  speed %d/%d",
		p->name, m->w, m->h, m->cycles, s,
		u->running ? GRN "RUN" OFF : "PAUSED", u->speed + 1, NSPEEDS);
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

static void draw_editor(Ui *u)
{
	Editor *e = &u->ed;
	int i, bad;
	put(2, 56, BOLD YEL "editing %d,%d" OFF, u->sx, u->sy);
	put(3, 56, "┌" WLINE "┐");
	for (i = 0; i < MAX_LINES; i++) {
		bad = (i + 1 == u->errline);
		if (i < e->n)
			put(4 + i, 56, "│%s%c%-19s" OFF "│", bad ? RED : "",
				bad ? '!' : ' ', e->line[i]);
		else
			put(4 + i, 56, "│" DIM " ~" OFF "%18s│", "");
	}
	put(4 + MAX_LINES, 56, "└" WLINE "┘");
	put(20, 56, "ln %d/%d  col %d/%d", e->cy + 1, MAX_LINES, e->cx, MAX_LINE_LEN);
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

static void draw_score(Ui *u, Machine *m)
{
	Score s; 
	char best[48] = "";
	int st = mach_status(m); 
	if (st == ST_FAILED)
		return; 
	if (u->sv.solved)
		snprintf(best, sizeof(best), "   best %dc %dn %di", u->sv.cycles, u->sv.nodes, u->sv.instrs);
	mach_score(m, &s); 
	if (st == ST_SOLVED)
		put(22, 2, BOLD GRN "SOLVED" OFF "  cycles %d   nodes %d   instructions %d%s", s.cycles, s.nodes, s.instrs, best);
	else 
		put(22, 2, DIM "nodes %d   instructions %d%s" OFF, s.nodes, s.instrs, best); 
}

void ui_draw(Ui *u, Machine *m, Puzzle *p)
{
	int x, y;

	frame_begin();
	draw_title(u, m, p);
	draw_io(m);
	for (y = 0; y < m->h; y++)
		for (x = 0; x < m->w; x++)
			draw_node(u, m, x, y);
	if (u->editing) {
		draw_editor(u);
		if (u->msg[0])
			put(22, 2, RED "%s" OFF, u->msg);
		put(23, 2, DIM "esc: save   ctrl-c: discard   ctrl-k: delete line" OFF);
		cursor_at(4 + u->ed.cy, 58 + u->ed.cx);
	} else {
		draw_panel(u, m);
		draw_error(m);
		draw_score(u, m);
		put(23, 2, DIM "hjkl: select  e: edit  s: step  p: run/pause  +/-: speed  r: reset  q: quit" OFF);
	}
	frame_end();
}

static void autosave(Ui *u, Machine *m)
{
	if (!u->id)
		return; 
	save_snapshot(&u->sv, m);
	save_store(u->id, &u->sv);
}

static void record_best(Ui *u, Machine *m)
{
	Save *sv = &u->sv; 
	Score s; 
	mach_score(m, &s); 
	if (!sv->solved){
		sv->cycles = s.cycles;
		sv->nodes = s.nodes; 
		sv->instrs = s.instrs;
		sv->solved = 1; 
		return; 
	}
	if (s.cycles < sv->cycles)
		sv->cycles = s.cycles; 
	if (s.nodes < sv->nodes)
		sv->nodes = s.nodes;
	if (s.instrs < sv->instrs)
		sv->instrs = s.instrs;
}

static void edit_key(Ui *u, Machine *m, int k)
{
	int idx = u->sy * m->w + u->sx;
	char text[TEXT_LEN];
	ParseError err;
	int len;

	if (k == 3) {
		u->editing = 0;
		u->errline = 0;
		u->msg[0] = 0;
		return;
	}
	u->errline = 0;
	u->msg[0] = 0;
	if (k != 27) {
		ed_key(&u->ed, k);
		return;
	}
	ed_text(&u->ed, text);
	if (mach_load(m, idx, text, &err) == 0) {
		u->editing = 0;
		autosave(u, m);
		return;
	}
	u->errline = err.line;
	snprintf(u->msg, sizeof(u->msg), "line %d: %.64s", err.line, err.msg);
	if (err.line >= 1 && err.line <= u->ed.n)
		u->ed.cy = err.line - 1;
	len = (int)strlen(u->ed.line[u->ed.cy]);
	if (u->ed.cx > len)
		u->ed.cx = len;
}

static void step(Ui *u, Machine *m)
{
	if (mach_status(m) != ST_RUN)
		return;
	mach_tick(m);
	if (mach_status(m) == ST_RUN)
		return;

	u->running = 0;
	if (mach_status(m) == ST_SOLVED) {
		record_best(u, m);
		autosave(u, m);
	}
}

int ui_start(void)
{
	int rows, cols; 
	term_size(&rows, &cols);
	if (rows < 24 || cols < 80) {
		printf("terminal too small, need 80x24 (have %dx%d)\n", cols, rows);
		return -1;
	}
	if (term_open() < 0) {
		printf("not a terminal\n");
		return -1;
	}
	return 0;
}

void ui_stop(void)
{
	term_close();
}

int ui_run(Machine *m, Puzzle *p, const char *id)
{
	Ui u;
	long next = 0, wait;
	int k;
	memset(&u, 0, sizeof(u));
	u.speed = 1; 
	u.id = id; 
	if (id && save_load(id, &u.sv) == 0)
		save_apply(&u.sv, m);

	for (;;) {
		ui_draw(&u, m, p);
		wait = -1;
		if (u.running) {
			wait = next - now_ms();
			if (wait < 0)
				wait = 0;
		}
		k = term_key_wait((int)wait);

		if (u.running && now_ms() >= next) {
			step(&u, m);
			next = now_ms() + speeds[u.speed];
		}
		if (k <= 0)
			continue;
		if (u.editing) {
			edit_key(&u, m, k);
			continue;
		}
		if (k == 'q' || k == 3) {
			autosave(&u, m);
			break;
		}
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
		case 'p':
		case ' ':
			if (mach_status(m) == ST_RUN) {
				u.running = !u.running;
				next = now_ms();
			}
			break;
		case 's':
			u.running = 0;
			step(&u, m);
			break;
		case '+':
		case '=':
			if (u.speed < NSPEEDS - 1)
				u.speed++;
			break;
		case '-':
		case '_':
			if (u.speed > 0)
				u.speed--;
			break;
		case 'r':
			u.running = 0;
			mach_reset(m);
			break;
		case 'e':
		case 13:
			u.running = 0;
			mach_reset(m);
			ed_load(&u.ed, m->text[u.sy * m->w + u.sx]);
			u.editing = 1;
			break;
		}
	}
	return 0;
}