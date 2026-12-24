#include "menu.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "puzzle.h"
#include "save.h"
#include "term.h"
#include "ui.h"
#include <dirent.h>

#define MAX_LEVELS 16

typedef struct {
        char path[300];
        char id[64];
        char name[40];
        char desc[200];
        int w, h; 
        int solved, cycles, nodes, instrs;
} Level;

static int by_id(const void *a, const void *b)
{
        return strcmp(((const Level *)a)->id, ((const Level *)b)->id);
}

static int scan(Level *lv, int max)
{
        DIR *d = opendir("puzzles"); 
        struct dirent *e;
        Puzzle p; 
        ParseError err; 
        int n = 0, len;

        if (!d)
                return 0; 
        while (n < max && (e = readdir(d))) {
                len = (int)strlen(e->d_name);
                if (len < 5 || strcmp(e->d_name + len - 4, ".puz"))
                        continue;
                snprintf(lv[n].path, sizeof(lv[n].path), "puzzles/%s", e->d_name);
                if (puzzle_load(lv[n].path, &p, &err) < 0)
                        continue; 
                snprintf(lv[n].id, sizeof(lv[n].id), "%.*s", len - 4, e->d_name);
                strcpy(lv[n].name, p.name);
                strcpy(lv[n].desc, p.desc);
                lv[n].w = p.w;
                lv[n].h = p.h;

                n++;
        }
        closedir(d);
        qsort(lv, n, sizeof(Level), by_id);
        return n; 
}

static void load_bests(Level *lv, int n)
{
        Save sv; 
        int i; 
        for (i = 0; i < n; i++) {
                save_load(lv[i].id, &sv);
                lv[i].solved = sv.solved;
                lv[i].cycles = sv.cycles; 
                lv[i].nodes = sv.nodes; 
                lv[i].instrs = sv.instrs; 
        }
}

static void draw_menu(Level *lv, int n, int sel)
{
        Level *l; 
        char *p, *nl; 
        int i, done = 0, row, len; 
        for(i = 0; i < n; i++)
                done += lv[i].solved; 
        
        frame_begin();
        put(1, 2, BOLD "tinynode" OFF "   %d/%d solved", done, n);
        for (i = 0; i < n; i++) {
                l = &lv[i];
                put(3+ i, 3, "%s%c %2d  %-22s %dx%d" OFF, i == sel ? BOLD YEL : "", i == sel ? '>' : ' ',
			i + 1, l->name, l->w, l->h);
                if (l->solved)
                        put(3 + i, 40, GRN "solved" OFF "   %dc %dn %di", l->cycles, l->nodes, l->instrs); 
        }

        p = lv[sel].desc;
        row = 20;
        while (*p && row <= 22) {
                nl = strchr(p, '\n');
                len = nl ? (int)(nl - p) : (int)strlen(p); 
                put(row++, 2, "%.*s", len > 76 ? 76 : len, p);
                p = nl ? nl + 1 : p + len;
        }
        put(23, 2, DIM "j/k or arrows: choose   enter: play   q: quit" OFF);
        frame_end();
}

static void play(Level *l)
{
        Machine m; 
        Puzzle p; 
        ParseError err; 

        if(puzzle_load(l->path, &p, &err) < 0)
                return; 
        if(puzzle_setup(&m, &p) < 0)
                return;
        ui_run(&m, &p, l->id);
}

int menu_run(void)
{
        Level lv[MAX_LEVELS];
        int n, sel = 0, k, i; 
        n = scan(lv, MAX_LEVELS); 
        if (n == 0) {
                printf("no puzzles found, start game from proj folder\n");
                return 1;
        }
        load_bests(lv, n);
        for (i = n - 1; i >= 0; i--)
                if (!lv[i].solved)
                        sel = i; 
        if (ui_start() < 0)
                return 1; 
        for (;;) {
                draw_menu(lv, n, sel);
                k = term_key_wait(-1);
                if (k <= 0)
                        continue; 
                if (k == 'q' || k == 3)
                        break;
                
                switch (k)
                {
                case KEY_UP:
                case 'k':
                        if (sel > 0)
                                sel--;
                        break;
                case KEY_DOWN:
                case 'j':
                        if (sel < n - 1)
                                sel++;
                        break;
                case 13: 
                        play(&lv[sel]);
                        load_bests(lv, n);
                        break;
                }
        }
        ui_stop();
        return 0;
}