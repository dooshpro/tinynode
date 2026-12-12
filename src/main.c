#include <stdio.h>
#include <string.h>
#include "parser.h"
#include <stdlib.h>

#define VERSION "1.0"

int main(int argc, char **argv)
{
	if (argc == 2 && !strcmp(argv[1], "--version")) {
		printf("tinynode %s\n", VERSION);
		return 0;
	}

	if (argc == 3 && !strcmp(argv[1], "--parse")) {
		FILE *f = fopen(argv[2], "rb");
		char *text, a[16], b[16];
		long size;
		Program prog;
		ParseError err;
		int i;

		if (!f) {
			perror(argv[2]);
			return 1;
		}
		fseek(f, 0, SEEK_END);
		size = ftell(f);
		rewind(f);
		text = malloc(size + 1);
		fread(text, 1, size, f);
		text[size] = 0;
		fclose(f);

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

	if (argc > 1) {
		printf("usage: tinynode [--version | --parse file]\n");
		return 1;
	}
	printf("tinynode %s\n", VERSION);
	printf("beeeeeeeeeep\n");
	return 0;
}