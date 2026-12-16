#include "vm.h"

static const int prio[4] = {D_UP, D_LEFT, D_RIGHT, D_DOWN};

void node_reset(Node *n)
{
        n->acc = 0;
        n->bak = 0; 
        n->pc = 0; 
        n->last = -1;
        n->have = 0;
        n->cur = NULL;
        n->state = S_IDLE;
        n->pos = 0;
        n->bad = 0;
}

void node_init(Node *n)
{
        node_reset(n); 
        for (int i = 0; i < 4; i++)
                n->nb[i] = NULL;
        n->kind = K_CODE;
        n->data = NULL;
        n->ndata = 0;
}

static int getval(Node *n, Arg a)
{
        if (a.kind == ARG_NUM)
                return a.value;
        if (a.kind == ARG_ACC)
                return n->acc;
        return 0;
}

static int srcval(Node *n, Instr *in)
{
        if (n->have)
                return n->held;
        return getval(n, in->src);
}

static int realport(Node *n, ArgKind k)
{
        if (k == ARG_LAST)
                return n->last;
        return k - ARG_UP;
}

static void run (Node *n, Instr *in, int v)
{
        int next = n->pc + 1; 
        int t; 

        switch (in->op){
                case OP_NOP:
                        break;
                case OP_MOV:
                        if (in->dst.kind == ARG_ACC)
                                n->acc = v;
                        break;
                case OP_SWP:
                        t = n->acc;
                        n->acc = n->bak;
                        n->bak = t; 
                        break;
                case OP_SAV:
                        n->bak = n->acc;
                        break;
                case OP_ADD:
                        n->acc = clamp(n->acc + v);
                        break;
                case OP_SUB: 
                        n->acc = clamp(n->acc - v);
                        break;
                case OP_NEG:
                        n->acc = -n->acc;
                        break;
                case OP_JMP: 
                        next = in->target;
                        break;
                case OP_JEZ: 
                        if (n->acc == 0)
                                next = in->target;
                        break;
                case OP_JNZ:
                        if (n->acc != 0)
                                next = in->target; 
                        break; 
                case OP_JGZ:
                        if (n->acc > 0)
                                next = in->target;
                        break;
                case OP_JLZ:
		        if (n->acc < 0)
			        next = in->target;
		        break;
	        case OP_JRO:
                        next = n->pc + v;
                        if (next < 0)
                                next = 0; 
                        if (next >= n->prog.count)
                                next = n->prog.count - 1; 
                        break;
        }

        if (next >= n->prog.count)
                next = 0; 
        n->pc = next; 
}

static void io_plan(Node *n)
{
	n->got = 0;
	n->sent = 0;
	n->why = "";

	if (n->kind == K_OUT) {
		n->state = S_RWAIT;
		n->port = D_UP;
		return;
	}
	if (n->pos >= n->ndata) {
		n->state = S_IDLE;
		return;
	}
	n->state = S_WWAIT;
	n->port = D_DOWN;
	n->val = n->data[n->pos];
}

static void io_commit(Node *n)
{
        if (n->kind == K_IN) {
                if (n->state == S_WWAIT && n->sent)
                        n->pos++;
                return;
        }
        if (!n->got)
                return;
        if (!n->bad && (n->pos >= n->ndata || n->data[n->pos] != n->gotval)) {
                n->bad = 1; 
                n->badat = n->pos;
                n->badgot = n->gotval;
        }
        n->pos++;
}

static void plan(Node *n)
{
        Instr *in; 

        n->got = 0; 
        n->sent = 0;
        n->why = "";
        if (n->kind != K_CODE) {
                io_plan(n);
                return;
        }
        if (n->prog.count == 0) {
                n->state = S_IDLE; 
                return; 
        }
        in = &n->prog.code[n->pc];
        n->cur = in; 
        n->state = S_RUN; 

        if (!n->have && is_port(in->src.kind)) {
                        n->port = realport(n, in->src.kind);
                        if (n->port >= 0) {
                                n->state = S_RWAIT;
                                return; 
                        }
        }
        if (in->op == OP_MOV && is_port(in->dst.kind)) {
                n->port = realport(n, in->dst.kind);
                if (n->port >= 0) {
                        n->val = srcval(n, in); 
                        n->state = S_WWAIT;
                }
        }
}

static void match(Node *r)
{
        Node *w; 
        int i, d; 
        
        if (r->state != S_RWAIT)
                return; 
        
        for (i = 0; i < 4; i++) {
                d = prio[i];
                if (r->port != D_ANY && r->port !=d)
                        continue;
                w = r->nb[d];
                if (!w || w->state != S_WWAIT || w->sent)
                        continue;
                //d^1 flips up down and left right
                if (w->port != D_ANY && w->port != (d ^ 1))
                        continue; 
                
                r->got = 1;
                r->gotval = w->val;
                w->sent = 1;
                if (r->port == D_ANY)
                        r->last = d;
                if (w->port == D_ANY)
                        w->last = d ^ 1; 
                return;
        }
}

static void commit (Node *n)
{
        Instr *in = n->cur; 
        int v; 
        
        if (n->kind != K_CODE) {
                io_commit(n);
                return;
        }

        switch (n->state) {
        case S_IDLE: 
                return; 
        case S_RWAIT: 
                if (!n->got) {
                        n->why = "waiting to read";
                        return;
                }
                if (in->op == OP_MOV && is_port(in->dst.kind)) {
                        n->have = 1; 
                        n->held = n->gotval;
                        n->why = "got it, passing on"; 
                        return;
                }
                run(n, in, n->gotval); 
                return; 
        case S_WWAIT: 
                if(!n->sent) {
                        n->why = "waiting to write";
                        return; 
                }
                n->have = 0;
                run(n, in, 0); 
                return; 
        default:
                v = srcval(n, in);
                n->have = 0; 
                run(n, in, v); 
        }
}

void vm_tick(Node **list, int count) //yeah big brain...
{
        int i; 

        for(i = 0; i < count; i++)
                plan(list[i]);
        for(i = 0; i < count; i++)
                match(list[i]);
        for (i = 0; i < count; i++)
                commit(list[i]);
}