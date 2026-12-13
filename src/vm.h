#ifndef VM_H
#define VM_H

#include "parser.h"

typedef struct
{
	Program prog; 
	int acc, bak; 
	int pc;
} Node;

static inline int clamp(int v)
{
	if (v > 999)
		return 999;
	if (v < -999)
		return -999;
	return v; 
}

static inline int is_port(ArgKind k)
{
	return k >= ARG_UP;
}

void node_init(Node *n); 
int node_step(Node *n);

#endif