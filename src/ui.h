#ifndef UI_H
#define UI_H

#include "machine.h"
#include "puzzle.h"

typedef struct {
        int sx, sy;
} Ui;

void ui_draw(Ui *u, Machine *m, Puzzle *p);
int ui_run(Machine *m, Puzzle *p);

#endif