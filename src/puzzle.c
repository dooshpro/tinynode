#include <string.h>
#include "puzzle.h"

int puzzle_builtin(int which, Puzzle *p)
{
        static int vals[6] = {5, -3, 7, 0, 12, -40};
        int i; 

        if (which < 0 || which > 1)
                return -1; 
        
        memset(p, 0, sizeof(*p)); 
        p->w = 1; 
        p->h = which == 0 ? 1 : 2; 
        p->nin = 1; 
        p->nout = 1; 
        p->in[0].n = 6; 
        p->out[0].n = 6; 
        strcpy(p->name, which == 0 ? "pass" : "double"); 

        for (i = 0; i < 6; i++) {
                p->in[0].data[i] = vals[i];
                p->out[0].data[i] = which == 0 ? vals[i] : vals[i] * 2; 
        }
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