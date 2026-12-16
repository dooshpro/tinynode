#include "machine.h"

Node *mach_at(Machine *m, int x, int y)
{
        return &m->nodes[y * m->w + x]; 
}

int mach_init(Machine *m, int w, int h)
{
        int x, y; 
        Node *n; 

        if (w < 1 || h < 1 || w > MAX_W || h > MAX_H)
                return -1; 
        
        m-> w = w; 
        m->h = h; 
        m->n = w*h; 
        m->nio = 0;
        m->nlist = m->n;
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

int mach_add_in(Machine *m, int col, int *data, int n)
{
        Node *io, *top;

        if (col < 0 || col >= m->w || m->nio >= MAX_IO)
                return -1;

        io = &m->io[m->nio++];
        node_init(io);
        io->kind = K_IN;
        io->data = data;
        io->ndata = n;

        top = mach_at(m, col, 0);
        io->nb[D_DOWN] = top;
        top->nb[D_UP] = io;
        m->list[m->nlist++] = io;
        return 0;
}

int mach_add_out(Machine *m, int col, int *data, int n)
{
        Node *io, *bot;

        if (col < 0 || col >= m->w || m->nio >= MAX_IO)
                return -1;

        io = &m->io[m->nio++];
        node_init(io);
        io->kind = K_OUT;
        io->data = data;
        io->ndata = n;

        bot = mach_at(m, col, m->h - 1);
        io->nb[D_UP] = bot;
        bot->nb[D_DOWN] = io;
        m->list[m->nlist++] = io;
        return 0;
}

int mach_status(Machine *m)
{
        Node *n;
        int i, done = 1;

        for (i = 0; i < m->nio; i++) {
                n = &m->io[i];
                if (n->kind != K_OUT)
                        continue;
                if (n->bad)
                        return ST_FAILED;
                if (n->pos < n->ndata)
                        done = 0;
        }
        return done ? ST_SOLVED : ST_RUN;
}

void mach_tick(Machine *m)
{
        vm_tick(m->list, m->nlist); 
        m->cycles++;
}

void mach_reset(Machine *m)
{
	for (int i = 0; i < m->nlist; i++)
		node_reset(m->list[i]);
	m->cycles = 0;
}