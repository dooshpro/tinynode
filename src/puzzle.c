#include <string.h>
#include "puzzle.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>

static char *trim(char *s)
{
        char *e;

        while (isspace((unsigned char)*s))
                s++;
        e = s + strlen(s);
        while (e > s && isspace((unsigned char)e[-1]))
                *--e = 0;
        return s;
}

static int bad(ParseError *err, int line, char *msg)
{
        err->line = line; 
        strcpy(err->msg, msg);
        return -1;
}

static int read_stream(char *s, Stream *st)
{
        char *end; 
        long v;
        int got = 0;

        st->n = 0;
        for(;;) {
                v = strtol(s, &end, 10);
                if (end == s)
                        break;
                s = end; 
                if (v < -999 || v > 999)
                        return -1;
                if (!got) {
                        st->col = v;
                        got = 1; 
                        continue;
                }
                if (st->n >= MAX_STREAM)
                        return -1;
                st->data[st->n++] = v;
        }
        if (*trim(s) || st->n == 0)
                return -1;
        return 0;
}

static int cols_ok(Stream *s, int n, int w)
{
        int i, j; 

        for (i = 0; i < n; i++) {
                if (s[i].col < 0 || s[i].col >= w)
                        return 0; 
                for (j = 0; j < i; j++)
                        if(s[j].col == s[i].col)
                                return 0;
        }
        return 1; 
}

static int do_line(Puzzle *p, char *key, char *val, int line, ParseError *err)
{
        int w, h; 

        if (!strcmp(key, "name")) {
                strncpy(p->name, val, sizeof(p->name) - 1);
        } else if (!strcmp(key, "desc")) {
                if (p->desc[0])
                        strncat(p->desc, "\n", sizeof(p->desc) - strlen(p->desc) - 1);
                strncat(p->desc, val, sizeof(p->desc) - strlen(p->desc) - 1);
        } else if (!strcmp(key, "size")) {
                if (sscanf(val, "%d %d", &w, &h) != 2 || w < 1 || h < 1 || w > MAX_W || h > MAX_H)
                        return bad(err, line, "bad size (w h, max 4 3)");
                p->w = w;
                p->h = h; 
        } else if (!strcmp(key, "in")) {
                if (p->nin >= MAX_W || read_stream(val, &p->in[p->nin]) < 0)
                        return bad(err, line, "bad in line (col, then 1-32 numbers)");
                p->nin++;
        } else if (!strcmp(key, "out")) {
                if (p->nout >= MAX_W || read_stream(val, &p->out[p->nout]) < 0)
                        return bad(err, line, "bad out line (col, then 1-32 numbers)");
                p->nout++;
        } else {
                err->line = line; 
                snprintf(err->msg, sizeof(err->msg), "unknown key '%s'", key);
                return -1;
        }
        return 0;
}

int puzzle_load(char *path, Puzzle *p, ParseError *err)
{
        FILE *f = fopen(path, "r");
        char buf[512];
        char *key, *val;
        int line = 0, rc = 0;

        if (!f)
                return bad(err, 0, "can't open file");
        memset(p, 0, sizeof(*p));

        while(rc == 0 && fgets(buf, sizeof(buf), f)) {
                line ++;
                key = trim(buf); 
                if (*key == 0 || *key == '#')
                        continue;
                val = strchr(key, ':');
                if (!val) {
                        rc = bad(err, line, "expected 'key: value'");
                        break;
                }
                *val++ = 0;
                rc = do_line(p, trim(key), trim(val), line, err);
        }
        fclose(f);
        if (rc < 0)
                return -1;
        
        if (!p->w)
                return bad(err, 0, "no size line");
        if (!p->nin || !p->nout)
                return bad(err, 0, "need at least one in and one out");
        if (!cols_ok(p->in, p->nin, p->w) || !cols_ok(p->out, p->nout, p->w))
                return bad(err, 0, "in/out column out of range or used twice");
        if (!p->name[0])
                strcpy(p->name, "untitled");
        return 0;
}

int puzzle_setup(Machine *m, Puzzle *p)
{
        int i; 

        if (mach_init(m, p->w, p->h) < 0)
                return -1; 
        for (i = 0; i < p->nin; i++)
                if (mach_add_in(m, p->in[i].col, p->in[i].data, p->in[i].n) < 0)
                        return -1; 
        for (i = 0; i < p->nout; i++)
                if (mach_add_out(m, p->out[i].col, p->out[i].data, p->out[i].n) < 0)
                        return -1;
        return 0;
}