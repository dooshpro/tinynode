#include <stdio.h>
#include <string.h>
#include "parser.h"
#include <stdlib.h>
#include "vm.h"

#define VERSION "1.0"
#define MAXN 8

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

int netrun(int cycles, char **files, int nfiles)
{
	Node nodes[MAXN];
	Node *list[MAXN];
	ParseError err;
	char *text;
	int i, t;

	if (nfiles > MAXN) {
		printf("max %d nodes\n", MAXN);
		return 1;
	}
	for (i = 0; i < nfiles; i++) {
		text = slurp(files[i]);
		if (!text) {
			perror(files[i]);
			return 1;
		}
		if (parse_program(text, &nodes[i].prog, &err) < 0) {
			printf("%s: line %d: %s\n", files[i], err.line, err.msg);
			return 1;
		}
		free(text);
		node_init(&nodes[i]);
		list[i] = &nodes[i];
	}

	for (i = 0; i < nfiles; i++) {
		if (i > 0)
			nodes[i].nb[D_LEFT] = &nodes[i - 1];
		if (i < nfiles - 1)
			nodes[i].nb[D_RIGHT] = &nodes[i + 1];
	}
	for(t = 1; t <= cycles; t++) {
		vm_tick(list, nfiles);
		for (i = 0; i < nfiles; i++)
			show(&nodes[i], i, t);
		if (nfiles > 1)
			printf("\n");
	}
	return 0;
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

	if (argc > 1) {
		printf("usage: tinynode [--version | --parse file | --net cycles file...]\n");
		return 1;
	}
	printf("tinynode %s\n", VERSION);
	printf("beeeeeeeeeep\n");
	return 0;
}