#include "vm.h"

void node_init(Node *n)
{
        n->acc = 0;
        n->bak = 0; 
        n->pc = 0; 
}

static int getval(Node *n, Arg a)
{
        if (a.kind == ARG_NUM)
                return a.value;
        if (a.kind == ARG_ACC)
                return n->acc;
        return 0;
}

int node_step(Node *n)  //caller make sure pc > 0
{
        Instr *in = &n->prog.code[n->pc];
        int next = n->pc + 1; 
        int v, t;

        if (is_port(in->src.kind) || is_port(in->dst.kind))
                return -1;
        
        switch (in->op)
        {
        case OP_NOP:
                break;
        case OP_MOV:
                v = getval(n, in->src);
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
                n->acc = clamp(n->acc + getval(n, in->src));
                break;
        case OP_SUB:
                n->acc = clamp(n->acc - getval(n, in->src));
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
                next = n->pc + getval(n, in->src);
                if (next < 0)
                        next = 0;
                if (next >= n->prog.count)
                        next = n->prog.count - 1; 
                break; 
        }

        if (next >= n->prog.count)
                next = 0;
        n->pc = next;
        return 0;
}