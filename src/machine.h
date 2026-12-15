#ifndef MACHINE_H
#define MACHINE_H

#include "vm.h"

#define MAX_W 4
#define MAX_H 3
#define MAX_NODES (MAX_W * MAX_H)

typedef struct
{
        Node nodes[MAX_NODES]; 
        Node *list[MAX_NODES]; 
        int w, h, n; 
        int cycles; 
} Machine;

int mach_init(Machine *m, int w, int h); 
int mach_load(Machine *m, int idx, const char *text, ParseError *err); 
Node *mach_at(Machine *m, int x, int y); 
void mach_tick(Machine *m); 
void mach_reset(Machine *m); 

#endif