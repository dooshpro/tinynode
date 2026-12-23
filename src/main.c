#include <stdio.h>
#include <string.h>
#include "parser.h"
#include <stdlib.h>
#include "vm.h"
#include "machine.h"
#include "puzzle.h"
#include "ui.h"

#define VERSION "1.0"

char *slurp(char *path)
{
	FILE *f = fopen(path, "rb");
	char *t;
	long size;

	if (!f)
		return NULL;
	fseek(f, 0, SEEK_END);
	size = ftell(f);
	rewind(f);
	t = malloc(size + 1);
	fread(t, 1, size, f);
	t[size] = 0;
	fclose(f);
	return t;
}

void show(Node *n, int idx, int t)
{
	char a[16], b[16];
	Instr *in = n->cur;

	if (n->state == S_IDLE) {
		printf("%3d n%d  idle\n", t, idx);
		return;
	}
	arg_str(in->src, a, 16);
	arg_str(in->dst, b, 16);
	printf("%3d n%d L%-2d %-4s %-6s %-6s", t, idx, in->line,
		op_name(in->op), a, b);
	if (op_is_jump(in->op))
		printf("->%d", in->target);
	printf(" | acc=%d bak=%d pc=%d %s\n", n->acc, n->bak, n->pc, n->why);
}

char flag(Node *n)
{
	if (n->state == S_IDLE)
		return '.';
	if (n->state == S_RWAIT && !n->got)
		return 'r';
	if (n->state == S_WWAIT && !n->sent)
		return 'w';
	return '-';
}

void dump(Machine *m)
{
	int x, y;
	Node *n;

	printf("cycle %d\n", m->cycles);
	for (y = 0; y < m->h; y++) {
		for (x = 0; x < m->w; x++) {
			n = mach_at(m, x, y);
			printf("%4d %4d %c | ", n->acc, n->bak, flag(n));
		}
		printf("\n");
	}
	printf("\n");
}

void iostat(Machine *m)
{
	Node *n;
	int i;

	for (i = 0; i < m->nio; i++) {
		n = &m->io[i];
		printf("%s%d %d/%d%s\t", n->kind == K_IN ? "in" : "out", i,
			n->pos, n->ndata, n->bad ? " BAD" : "");
	}
	printf("\n\n");
}

int loadfiles(Machine *m, char **files, int nfiles)
{
	ParseError err;
	char *text;
	int i;

	for (i = 0; i < nfiles; i++) {
		if (!strcmp(files[i], "-"))
			continue;
		text = slurp(files[i]);
		if (!text) {
			perror(files[i]);
			return -1;
		}
		if (mach_load(m, i, text, &err) < 0) {
			printf("%s: line %d: %s\n", files[i], err.line, err.msg);
			return -1;
		}
		free(text);
	}
	return 0;
}

int netrun(int cycles, char **files, int nfiles)
{
	Machine m;
	int i, t;

	if (mach_init(&m, nfiles, 1) < 0) {
		printf("max %d nodes in a row\n", MAX_W);
		return 1;
	}
	if (loadfiles(&m, files, nfiles) < 0)
		return 1;

	for(t = 1; t <= cycles; t++) {
		mach_tick(&m);
		for (i = 0; i < nfiles; i++)
			show(&m.nodes[i], i, t);
		if (nfiles > 1)
			printf("\n");
	}
	return 0;
}

int gridrun(char *dims, int cycles, char **files, int nfiles)
{
	Machine m;
	int w, h, t;

	if (sscanf(dims, "%dx%d", &w, &h) != 2 || mach_init(&m, w, h) < 0) {
		printf("bad size, max %dx%d\n", MAX_W, MAX_H);
		return 1;
	}
	if (nfiles > m.n) {
		printf("%d files but only %d nodes\n", nfiles, m.n);
		return 1;
	}
	if (loadfiles(&m, files, nfiles) < 0)
		return 1;

	printf("cells: acc bak flag (. idle, - ran, r wait read, w wait write)\n\n");
	for (t = 0; t < cycles; t++) {
		mach_tick(&m);
		dump(&m);
		printf("\n");
	}
	return 0;
}

int setup(char *path, Puzzle *p, Machine *m, char **files, int nfiles)
{
	ParseError perr;

	if (puzzle_load(path, p, &perr) < 0) {
		if (perr.line)
			printf("%s: line %d: %s\n", path, perr.line, perr.msg);
		else
			printf("%s: %s\n", path, perr.msg);
		return -1;
	}
	if (puzzle_setup(m, p) < 0) {
		printf("puzzle is broken\n");
		return -1;
	}
	if (nfiles > m->n) {
		printf("%d files but only %d nodes\n", nfiles, m->n);
		return -1;
	}
	return loadfiles(m, files, nfiles);
}

int uirun(char *path, char **files, int nfiles)
{
	Machine m;
	Puzzle p;
	if (setup(path, &p, &m, files, nfiles) < 0)
		return 1;
	return ui_run(&m, &p);
}

int puzzlerun(char *path, int cycles, char **files, int nfiles)
{
	Machine m;
	Puzzle p;
	Node *n;
	Score sc; 
	int t, i, st = ST_RUN;
	if (setup(path, &p, &m, files, nfiles) < 0)
		return 1;

	printf("puzzle: %s (%dx%d)\n", p.name, p.w, p.h);
	if (p.desc[0])
		printf("%s\n", p.desc);
	printf("\n");

	for (t = 0; t < cycles && st == ST_RUN; t++) {
		mach_tick(&m);
		dump(&m);
		iostat(&m);
		st = mach_status(&m);
	}

	if (st == ST_SOLVED) {
		mach_score(&m, &sc);
		printf("solved in %d cycles, %d nodes, %d instructions\n", sc.cycles, sc.nodes, sc.instrs);
		return 0;
	}
	if (st == ST_FAILED) {
		for (i = 0; i < m.nio; i++) {
			n = &m.io[i];
			if (n->kind != K_OUT || !n->bad)
				continue;
			printf("wrong output #%d: ", n->badat + 1);
			if (n->badat < n->ndata)
				printf("expected %d, ", n->data[n->badat]);
			else
				printf("too many values, ");
			printf("got %d\n", n->badgot);
		}
		return 1;
	}
	printf("ran out of cycles\n");
	return 1;
}

int main(int argc, char **argv)
{
	if (argc == 2 && !strcmp(argv[1], "--version")) {
		printf("tinynode %s\n", VERSION);
		return 0;
	}

	if (argc == 3 && !strcmp(argv[1], "--parse")) {
		char *text = slurp(argv[2]);
		char a[16], b[16];
		Program prog;
		ParseError err;
		int i;

		if (!text) {
			perror(argv[2]);
			return 1;
		}
		if (parse_program(text, &prog, &err) < 0) {
			printf("line %d: %s\n", err.line, err.msg);
			return 1;
		}
		free(text);

		for (i = 0; i < prog.count; i++) {
			arg_str(prog.code[i].src, a, 16);
			arg_str(prog.code[i].dst, b, 16);
			printf("%2d  %-4s %-6s %-6s", i, op_name(prog.code[i].op), a, b);
			if (op_is_jump(prog.code[i].op))
				printf(" -> %d", prog.code[i].target);
			printf("\n");
		}
		return 0;
	}
	if (argc >= 4 && !strcmp(argv[1], "--net"))
		return netrun(atoi(argv[2]), argv + 3, argc - 3);

	if (argc >= 5 && !strcmp(argv[1], "--grid"))
		return gridrun(argv[2], atoi(argv[3]), argv + 4, argc - 4);

	if (argc >= 4 && !strcmp(argv[1], "--puzzle"))
		return puzzlerun(argv[2], atoi(argv[3]), argv + 4, argc - 4);

	if (argc >= 3 && !strcmp(argv[1], "--ui"))
		return uirun(argv[2], argv + 3, argc - 3);

	if (argc > 1) {
		printf("usage: tinynode [--version | --parse file | --net cycles file...]\n");
		printf("                 | --grid WxH cycles file...\n");
		printf("                 | --puzzle file cycles file...\n");
		printf("                 | --ui puzzle file...]\n");
		return 1;
	}

	printf("tinynode %s\n", VERSION);
	printf("beeeeeeeeeep\n");
	return 0;
}