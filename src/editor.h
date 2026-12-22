#ifndef EDITOR_H
#define EDITOR_H
#include "parser.h"

typedef struct {
	char line[MAX_LINES][MAX_LINE_LEN + 1];
	int n;
	int cx, cy;
} Editor;

void ed_load(Editor *e, const char *text);
void ed_text(Editor *e, char *out);
void ed_key(Editor *e, int k);

#endif