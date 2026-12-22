#ifndef UI_H
#define UI_H

#include "machine.h"
#include "puzzle.h"
#include "editor.h"

typedef struct {
	int sx, sy;
	int editing;
	int errline;
	int running;
	int speed;
	char msg[80];
	Editor ed;
} Ui;

void ui_draw(Ui *u, Machine *m, Puzzle *p);
int ui_run(Machine *m, Puzzle *p);

#endif