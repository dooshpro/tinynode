#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "parser.h"

static char *names[] = {"NOP", "MOV", "SWP", "SAV", "ADD", "SUB", "NEG", "JMP", "JEZ", "JNZ", "JGZ", "JLZ", "JRO"};
static char *regnames[] = {"", "", "ACC", "NIL", "UP", "DOWN", "LEFT", "RIGHT", "ANY", "LAST"};

Program *gp;
ParseError *ge;
char lname[15][20];
int labpos[15];
int nl;
char jt[15][20];

int op_is_jump(Opcode op)
{
	return op >= OP_JMP && op <= OP_JLZ;
}

const char *op_name(Opcode op)
{
	return names[op];
}

void arg_str(Arg a, char *out, size_t n)
{
	if (a.kind == ARG_NUM)
		snprintf(out, n, "%d", a.value);
	else
		snprintf(out, n, "%s", regnames[a.kind]);
}

int islabel(char *s)
{
	if (!*s)
		return 0;
	while (*s) {
		if (!isalnum(*s) && *s != '_')
			return 0;
		s++;
	}
	return 1;
}

int getarg(char *t, Arg *a, int line)
{
	int i;
	char *end;
	long v;

	for (i = ARG_ACC; i <= ARG_LAST; i++) {
		if (!strcmp(t, regnames[i])) {
			a->kind = i;
			return 0;
		}
	}
	v = strtol(t, &end, 10);
	if (end == t || *end) {
		gp->count = 0;
		ge->line = line;
		sprintf(ge->msg, "don't know what '%s' is", t);
		return -1;
	}
	if (v > 999 || v < -999) {
		ge->line = line;
		sprintf(ge->msg, "number out of range (-999..999)");
		return -1;
	}
	a->kind = ARG_NUM;
	a->value = v;
	return 0;
}

int parse_program(const char *text, Program *prog, ParseError *err)
{
	char buf[MAX_LINE_LEN + 1];
	char *tok[10];
	char *s, *t;
	const char *p = text, *end;
	int line = 0, len, n, op, i, j, nargs, found;
	Instr *in;

	gp = prog;
	ge = err;
	prog->count = 0;
	nl = 0;

	while (*p) {
		end = strchr(p, '\n');
		if (!end)
			end = p + strlen(p);
		len = end - p;

		line++;
		if (line > MAX_LINES) {
			err->line = line;
			sprintf(err->msg, "too many lines (max 15)");
			return -1;
		}
		if (len > MAX_LINE_LEN) {
			err->line = line;
			sprintf(err->msg, "line too long (max 18 chars)");
			return -1;
		}
		memcpy(buf, p, len);
		buf[len] = 0;
		p = *end ? end + 1 : end;

		s = strchr(buf, '#');
		if (s)
			*s = 0;
		for (s = buf; *s; s++)
			*s = toupper(*s);

		s = strchr(buf, ':');
		if (s) {
			*s = 0;
			t = strtok(buf, " \t");
			if (!t || strtok(NULL, " \t") || !islabel(t)) {
				err->line = line;
				sprintf(err->msg, "bad label");
				return -1;
			}
			for (i = 0; i < nl; i++) {
				if (!strcmp(lname[i], t)) {
					err->line = line;
					sprintf(err->msg, "label '%s' defined twice", t);
					return -1;
				}
			}
			strcpy(lname[nl], t);
			labpos[nl] = prog->count;
			nl++;
			s++;
		} else
			s = buf;

		n = 0;
		for (t = strtok(s, " \t,\r"); t; t = strtok(NULL, " \t,\r"))
			tok[n++] = t;
		if (n == 0)
			continue;

		for (op = 0; op <= OP_JRO; op++)
			if (!strcmp(tok[0], names[op]))
				break;
		if (op > OP_JRO) {
			err->line = line;
			sprintf(err->msg, "unknown instruction '%s'", tok[0]);
			return -1;
		}

		nargs = 0;
		if (op == OP_MOV)
			nargs = 2;
		else if (op == OP_ADD || op == OP_SUB || op == OP_JRO || op_is_jump(op))
			nargs = 1;
		if (n - 1 != nargs) {
			err->line = line;
			sprintf(err->msg, "%s wants %d arg(s), got %d", tok[0], nargs, n - 1);
			return -1;
		}

		in = &prog->code[prog->count];
		memset(in, 0, sizeof(Instr));
		in->op = op;
		in->line = line;

		if (op == OP_MOV) {
			if (getarg(tok[1], &in->src, line) < 0)
				return -1;
			if (getarg(tok[2], &in->dst, line) < 0)
				return -1;
			if (in->dst.kind == ARG_NUM) {
				err->line = line;
				sprintf(err->msg, "can't write to a number");
				return -1;
			}
		} else if (op_is_jump(op)) {
			strcpy(jt[prog->count], tok[1]);
		} else if (nargs == 1) {
			if (getarg(tok[1], &in->src, line) < 0)
				return -1;
		}
		prog->count++;
	}

	for (i = 0; i < prog->count; i++) {
		if (!op_is_jump(prog->code[i].op))
			continue;
		found = -1;
		for (j = 0; j < nl; j++)
			if (!strcmp(lname[j], jt[i]))
				found = labpos[j];
		if (found == -1) {
			err->line = prog->code[i].line;
			sprintf(err->msg, "no such label '%s'", jt[i]);
			return -1;
		}
		prog->code[i].target = found;
	}
	return 0;
}
