#include "machine.h"

Node *mach_at(Machine *m, int x, int y)
{
        return &m->nodes[y * m->w + x]; 
}

int mach_init(Machine *m, int w, int h)
{
        int x, y, i; 
        Node *n; 

        if (w < 1 || h < 1 || w > MAX_W || h > MAX_H)
                return -1; 
        
        m-> w = w; 
        m->h = h; 
        m->n = w*h; 
        m->cycles = 0; 

        for (int i = 0; i < m->n; i++){
                node_init(&m->nodes[i]); 
                m->nodes[i].prog.count = 0; 
                m->list[i] = &m->nodes[i]; 
        }

        for (y = 0; y < h; y++) {
                for (x = 0; x < w; x++){
                        n = mach_at(m, x, y); 
                        if (y > 0)
                                n->nb[D_UP] = mach_at(m, x, y - 1);
                        if (y < h - 1)
                                n->nb[D_DOWN] = mach_at(m, x, y + 1);
                        if (x > 0)
                                n->nb[D_LEFT] = mach_at(m, x - 1, y); 
                        if (x < w - 1)
                                n->nb[D_RIGHT] = mach_at(m, x + 1, y);
                }
        }
        return 0;
}

int mach_load(Machine *m, int idx, const char *text, ParseError *err)
{
        return parse_program(text, &m->nodes[idx].prog, err); 
}

void mach_tick(Machine *m)
{
        vm_tick(m->list, m->n); 
        m->cycles++;
}

void mach_reset(Machine *m)
{
        for (int i = 0; i < m->n; i++)
                node_reset(&m->nodes[i]);
        m->cycles = 0;
}