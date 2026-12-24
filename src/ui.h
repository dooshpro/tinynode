#ifndef UI_H
#define UI_H

#include "machine.h"
#include "puzzle.h"
#include "editor.h"
#include "save.h"

typedef struct {
	int sx, sy;
	int editing;
	int errline;
	int running;
	int speed;
	char msg[80];
	const char *id; 
	Save sv; 
	Editor ed;
} Ui;

int ui_start(void);
void ui_stop(void);
void ui_draw(Ui *u, Machine *m, Puzzle *p);
int ui_run(Machine *m, Puzzle *p, const char *id);

#endif