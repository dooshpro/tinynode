#ifndef VM_H
#define VM_H

#include "parser.h"

enum { D_UP, D_DOWN, D_LEFT, D_RIGHT, D_ANY };
enum { S_IDLE, S_RUN, S_RWAIT, S_WWAIT }; 
enum { K_CODE, K_IN, K_OUT }; 

typedef struct Node Node; 

struct Node
{
	Program prog; 
	int acc, bak; 
	int pc;
	int last; 
	Node *nb[4];
	Instr *cur; 
	int state; 
	int port; 
	int val; 
	int have, held; 
	int got, gotval; 
	int sent; 
	const char *why; 
	int kind; 
	int *data; 
	int ndata; 
	int pos; 
	int bad, badat, badgot;
};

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
void vm_tick(Node **list, int count);
void node_reset(Node *n); 

#endif