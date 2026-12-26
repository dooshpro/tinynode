#ifndef TERM_H
#define TERM_H

#define OFF "\x1b[0m"
#define BOLD "\x1b[1m"
#define DIM "\x1b[2m"
#define RED "\x1b[31m"
#define GRN "\x1b[32m"
#define YEL "\x1b[33m"
#define REV "\x1b[7m"

enum { KEY_UP = 1000, KEY_DOWN, KEY_LEFT, KEY_RIGHT, KEY_HOME, KEY_END, KEY_DEL };

int term_open(void);
void term_close(void);
int term_key(void);
int term_key_wait(int ms);
void term_size(int *rows, int *cols);
void frame_begin(void);
void put(int row, int col, const char *fmt, ...);
void cursor_at(int row, int col);
void frame_end(void);

#endif