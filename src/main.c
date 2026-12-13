#include <stdio.h>
#include <string.h>
#include "parser.h"
#include <stdlib.h>
#include "vm.h"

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

void show(Node *n, Instr *in, int cyc)
{
	char a[16], b[16];

	arg_str(in->src, a, 16);
	arg_str(in->dst, b, 16);
	printf("%3d  L%-2d %-4s %-6s %-6s", cyc, in->line, op_name(in->op), a, b);
	if (op_is_jump(in->op))
		printf("-> %d", in->target);
	printf(" | acc=%d bak=%d pc=%d\n", n->acc, n->bak, n->pc);
}

int runfile(char *path, int cycles)
{
	char *text = slurp(path);
	ParseError err;
	Node node;
	Instr *in;
	int i;

	if (!text) {
		perror(path);
		return 1;
	}
	if (parse_program(text, &node.prog, &err) < 0) {
		printf("line %d: %s\n", err.line, err.msg);
		return 1;
	}
	free(text);

	node_init(&node);
	if (node.prog.count == 0) {
		printf("nothing to run\n");
		return 0;
	}

	for (i = 1; i <= cycles; i++) {
		in = &node.prog.code[node.pc];
		if (node_step(&node) < 0) {
			printf("%3d  L%-2d stuck, ports not wired up\n",
				i, in->line);
			break;
		}
		show(&node, in, i);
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
	if (argc == 3 || argc == 4) {
		if (!strcmp(argv[1], "--run"))
			return runfile(argv[2], argc == 4 ? atoi(argv[3]) : 10);
	}

	if (argc > 1) {
		printf("usage: tinynode [--version | --parse file | --run file [cycles]]\n");
		return 1;
	}
	printf("tinynode %s\n", VERSION);
	printf("beeeeeeeeeep\n");
	return 0;
}