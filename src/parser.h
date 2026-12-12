#ifndef PARSER_H
#define PARSER_H

#include <stddef.h>

#define MAX_LINES 15
#define MAX_LINE_LEN 18
#define LABEL_LEN 20

typedef enum {
	OP_NOP, 
	OP_MOV, 
	OP_SWP, 
	OP_SAV, 
	OP_ADD, 
	OP_SUB, 
	OP_NEG,
	OP_JMP, 
	OP_JEZ, 
	OP_JNZ, 
	OP_JGZ, 
	OP_JLZ,
	OP_JRO
} Opcode;

typedef enum {
	ARG_NONE, 
	ARG_NUM, 
	ARG_ACC, 
	ARG_NIL,
	ARG_UP, 
	ARG_DOWN, 
	ARG_LEFT, 
	ARG_RIGHT, 
	ARG_ANY, 
	ARG_LAST
} ArgKind;

typedef struct {
	ArgKind kind;
	int value;
} Arg;

typedef struct {
	Opcode op;
	Arg src;
	Arg dst;
	int target;
	int line;
} Instr;

typedef struct {
	Instr code[MAX_LINES];
	int count;
} Program;

typedef struct {
	int line;
	char msg[80];
} ParseError;

int parse_program(const char *text, Program *prog, ParseError *err);
int op_is_jump(Opcode op);
const char *op_name(Opcode op);
void arg_str(Arg a, char *out, size_t n);

#endif