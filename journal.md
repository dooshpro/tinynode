**12/12/2026 - ₍ᐢ. ̫.ᐢ₎**

haha this looks good now.
- `Node` is a tiny computer (`Program`, `acc`, `bak`, `pc`)
- `node_step()` runs 1 inst = 1 cycle
- all non port instr: NOP, MOV, SWP, SAV, ADD, SUB, NEG, JMP, JEZ, JNZ, JGZ, JLZ, JRO
- ADD and SUB clamp to -999 to 999
- jump use target (resolved by parser)
- JRO is relative to pc and calmped to program
- pc wraps to 0 when ends
- rn any inst touching port returns -1 (stuck). ill do ports today. 
- `is_port` is just `kind >= ARG_UP`, so ENUM ORDER IN `parser.h` MATTERS AGAIN!!!
- neg skips clamp cuz -x of anything in range is in range

```bash
doosh@doosh:~/dev/tinynode$ cat > /tmp/a.tn << 'EOF'
START: ADD 3
SAV
NEG
SWP
JMP START
EOF
./tinynode --run /tmp/a.tn 6

gcc build/main.o build/parser.o build/vm.o -o tinynode
  1  L1  ADD  3             | acc=3 bak=0 pc=1
  2  L2  SAV                | acc=3 bak=3 pc=2
  3  L3  NEG                | acc=-3 bak=3 pc=3
  4  L4  SWP                | acc=3 bak=-3 pc=4
  5  L5  JMP               -> 0 | acc=3 bak=-3 pc=0
  6  L1  ADD  3             | acc=6 bak=-3 pc=1
```

---

**11/12/2026 - ˶ˆ꒳ˆ˵**

i read this last week.
https://www.kernel.org/doc/Documentation/process/coding-style.rst

oh btw. the parser is somewhat completed. it was heavily inspired by intel 8085 and tis-100. 
- it takes text of one node and gives a `Program` (array of `Instr`).
- it handles #, labels, arg count and type check, 
- gives errors with line no. and message
- limit is 15 lines with 18 chars per line
- i took ai's help for about how should i approach it
- also that --parse file is temporary.
- a jmp can point label defined later so 1st pass records label, 2nd turns names to index.
- vm switches on `op`/`kind`
- also labels at the eof gets index == count. but since vm wraps pc to 0 its okay
- opcode and register names are parallel arrays indexed by enums. (and they have to match)

