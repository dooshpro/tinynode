#ifndef PUZZLE_H
#define PUZZLE_H

#include "machine.h"

#define MAX_STREAM 32

typedef struct {
        int col; 
        int n; 
        int data[MAX_STREAM];
} Stream;

typedef struct {
        char name[40]; 
        char desc[200];
        int w, h; 
        int nin, nout; 
        Stream in[MAX_W];
        Stream out[MAX_W]; 
} Puzzle;

int puzzle_load(char *path, Puzzle *p, ParseError *err); 
int puzzle_setup(Machine *m, Puzzle *p);

#endif