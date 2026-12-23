#ifndef MACHINE_H
#define MACHINE_H

#include "vm.h"

#define MAX_W 4
#define MAX_H 3
#define MAX_NODES (MAX_W * MAX_H)
#define MAX_IO 8
#define TEXT_LEN (MAX_LINES * (MAX_LINE_LEN + 1) + 1)

enum { ST_RUN, ST_SOLVED, ST_FAILED }; 

typedef struct
{
        int cycles; 
        int nodes; 
        int instrs; 
} Score;

typedef struct
{
        Node nodes[MAX_NODES]; 
        Node io[MAX_IO];
        Node *list[MAX_NODES + MAX_IO]; 
        int w, h, n; 
        int nio, nlist;
        char text[MAX_NODES][TEXT_LEN];
        int cycles; 
} Machine;

int mach_init(Machine *m, int w, int h); 
int mach_load(Machine *m, int idx, const char *text, ParseError *err); 
int mach_add_in(Machine *m, int col, int *data, int n); 
int mach_add_out(Machine *m, int col, int *data, int n); 
int mach_status(Machine *m); 
Node *mach_at(Machine *m, int x, int y); 
void mach_tick(Machine *m); 
void mach_reset(Machine *m); 
void mach_score(Machine *m, Score *s);

#endif