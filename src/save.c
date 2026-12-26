#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include "save.h"
#include <dirent.h>

static void dirpath(char *out, size_t n)
{
        char *home = getenv("HOME"); 
        snprintf(out, n, "%s/.tinynode", home ? home : ".");
}

static void filepath(char *out, size_t n, const char *id)
{
        char dir[200]; 
        dirpath(dir, sizeof(dir)); 
        snprintf(out, n, "%s/%s.sav", dir, id); 
}

int save_load(const char *id, Save *sv)
{
        char path[300], buf[64]; 
        FILE *f; 
        int node = -1, len, c, n, i; 
        memset(sv, 0, sizeof(*sv)); 
        filepath(path, sizeof(path), id);
        f = fopen(path, "r");
        if (!f)
                return -1; 

        while (fgets(buf, sizeof(buf), f)) {
                if (!strncmp(buf, "@node ", 6)) {
                        node = atoi(buf + 6);
                        if (node < 0 || node >= MAX_NODES)
                                node = -1; 
                } else if (node < 0) {
                        if (!strncmp(buf, "best:", 5) && sscanf(buf + 5, "%d %d %d", &c, &n, &i) == 3) {
                                sv->solved = 1; 
                                sv->cycles = c; 
                                sv->nodes = n; 
                                sv->instrs = i; 
                        }
                } else {
                        len = (int)strlen(sv->text[node]); 
                        if (len + (int)strlen(buf) < TEXT_LEN)
                                strcat(sv->text[node], buf);
                }
        }
        fclose(f);
        return 0;
}

int save_store(const char *id, Save *sv)
{
        char dir[200], path[300];
        FILE *f; 
        int i, len; 
        dirpath(dir, sizeof(dir));
        mkdir(dir, 0755); 
        filepath(path, sizeof(path), id); 
        f = fopen(path, "w"); 
        if (!f)
                return -1; 

        if (sv->solved)
                fprintf(f, "best: %d %d %d\n", sv->cycles, sv->nodes, sv->instrs);
        for (i = 0; i < MAX_NODES; i++) {
                len = (int)strlen(sv->text[i]);
                if (len == 0)
                        continue;
                fprintf(f, "@node %d\n%s", i, sv->text[i]);
                if (sv->text[i][len - 1] != '\n')
                        fprintf(f, "\n");
        }
        fclose(f);
        return 0; 
}

void save_snapshot(Save *sv, Machine *m)
{
        int i; 

        for (i = 0; i < m->n; i++) {
                strncpy(sv->text[i], m->text[i], TEXT_LEN - 1); 
                sv->text[i][TEXT_LEN - 1] = 0;
        }
}

void save_apply(Save *sv, Machine *m)
{
        ParseError err; 
        int i; 
        for (i = 0; i < m->n; i++)
                if (sv->text[i][0])
                        mach_load(m, i, sv->text[i], &err);
}

int save_wipe(void)
{
        char dir[200], path[300]; 
        DIR *d;
        struct dirent *e; 
        int len, n = 0; 
        dirpath(dir, sizeof(dir));
        d = opendir(dir);
        if(!d)
                return 0; 
        while ((e = readdir(d))) {
                len = (int)strlen(e->d_name); 
                if (len < 5 || strcmp(e->d_name + len - 4, ".sav"))
                        continue; 
                snprintf(path, sizeof(path), "%s/%s", dir, e->d_name);
                if (remove(path) == 0)
                        n++;
        }
        closedir(d);
        return n;
}