#ifndef SAVE_H
#define SAVE_H
#include "machine.h"

typedef struct{
        int solved; 
        int cycles, nodes, instrs; 
        char text[MAX_NODES][TEXT_LEN];
} Save;

int save_load(const char *id, Save *sv);
int save_store(const char *id, Save *sv);
int save_wipe(void);
void save_snapshot(Save *sv, Machine *m);
void save_apply(Save *sv, Machine *m);

#endif