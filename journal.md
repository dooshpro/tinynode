**26/12/2026 - (T_T)**

I HEAVILY USED GITHUB COPILOT IN THIS COMMIT!!
- added boot sequence and title screen
- also made a manual pdf (idea shamelessly copied from TIS-100. again.)
- im thinking about making a product website too. with a physical chip image. it will be funny.
- tbh there isnt much stuff to explain in this commit.

---
**24/12/2026 - (⁄ ⁄ᵒ̶̶̷́⁄⚰⁄ᵒ̶̶̷̀⁄ ⁄)**

- added few ez puzzles, then a menu with sorted file name and grid size and best score. 
- also code and best score is saved automatically now.
- in `/.tinynode`, puzzle save files have 
   - `best`:  cycles, nodes, instr
   - `@node`: starts code for node
```
best: 16 1 1
@node 0
MOV UP, DOWN
@node 1
```
![alt text](/img/mem1.png)![alt text](/img/mem2.png)
--- 

**23/12/2026 - ( ˘ω˘ )**

smol commit. i added scores to the puzzles. solved puzzles
get score with three numbers - cycles, nodes and instructions
- `mach_score(m, &score)` works it out from machine, nothing is stored anywhere
- its shown in `--ui` and `--puzzle`
- some issues ill try to fix today: 
        - scores arent remembered, so a bad run looks same as good run 
        - cycle counts waiting cycles too (ill use copilot for it fosho)
        - target score comparison
        
---
**22/12/2026 - (ง •̀_•́)ง**

da machine can run by itself now, not jus one `s` at time
- `p` or space: run/pause
- `s`: one step 
- `+/-`: speed - 2, 4, 10, 20 and 50 cycles/sec
- `r`: reset(also stops run)
- the key loop used to block on keyboard. now it waits with `poll()`
```
next = time of next tick
loop:
    draw
    wait for key but not past `next`
    if running and now >= next: tick, next = now + delay
    if key: handle it
```
- run stops on own on `SOLVED` or `FAILED`
- the title shows `RUN` or `PAUSED` and speed. (changed from `RUNNING` to `unsolved`)
- tick check is separate from key check (O . o)

---
**22/12/2026 - (╯°□°)╯︵ ┻━┻**

code editorrrrrrr >.<
- in `--ui`, select node and press enter. 
- all basic box features like tis100 code box 
- esc will save and parse text. if error, bad line will get a red !
- and cursor will jump to bad line and message will be shown at bottom
- `ctrl+c` throws the changes away
- editor works on array of lines (Editor) instead of flat text
- `ed_load` splits node text into lines when opened
- `ed_text` joins them back when pressed esc
- and `mach_load` does the same parse 
   - store as before, `editor.c` doesnt know anything about screen.
   - it only gets keys
- parsing replaces instruction array and nodes keep pointers into it (`cur`). 
- resetting first so nothing is pointing at the old code
- `mach_load` parses into temporary `Program` and only copies it if parse worked
- before this failed parse left half filled program in node. :anga:
- `term_key` reads escape sequence properly (idk how to explain this)
- also opening editor resets every node, not only the one we are editing. thats an issue rn. 


--- 

**18/12/2026 - ૮ • ﻌ - ა**

full screen view: `./tinynode --ui puzzle.puz nodefile...` 
- grid of node boxes(acc, bak, and what the node is doing)
- i tried to make it like the tis100 boxes but eh
- there is side panel with code of the selected node
- a `>` on the next line it will run + acc/bak/last/pc
- for cycle count there are statuses RUNNING/SOLVED/FAILED and a red line telling errors
- kept the keys like nudoku
- uh terminal resizing breaks the layout. ill read about it and try to fix that too.

```bash
 double input  1x2  cycle 12  RUNNING            node 0,0
                                              +--------------------+
 in 3/8 v12                                   |>MOV UP, DOWN       |
 +----------+  +----------+                   |                    |
 |ACC    0  |  |ACC    0  |                   ...
 |BAK    0  |  |BAK    0  |                   +--------------------+
 |RUN       |  |IDLE      |                  ACC    0   BAK    0
 +----------+  +----------+                  LAST NONE  PC 0
 out 2/8
 arrows/hjkl: select   s: step   r: reset   q: quit

 ```
---
**17/12/2026 - (ᵕ–﹏–)**

aaaachhooooow!!!

the puzzles come from .puz files now. and `--puzzle` takes a file path instead of a no.
```
name: pass thru
desc: move every number from input to output.
size: 1 1
in: 0 5 -3 7
out: 0 5 -3 7
```
- `size: w h` (max 4 3)
- `in:` / `out:` first no. is column, rest is stream. max 4 of each, one per column.
- `desc:` can be repeated. the lines get joined with \n.
- can use # comments too. 
---
**16/12/2026 - ᵔ⤙ᵔ**

yooo so now numbers can go in and come out of grid. and game can tell if output is right.
- input node sits above a top row node and sends no. to the node's UP port and only moves on when no. was taken.
- output node sits below bottom row node and reads its DOWN port. every no. that comes is compared to expected stream.
- puzzle: name, grid size, list of i/p and o/p streams (col + no.)
- `puzzle_setup` builds a machine from it
- `mach_status` says running, solved(every output got all its numbers and nothing was wrong) or failed (first wrong no.)
- also i didnt write a second struct. io nodes are normal `Node`s with a `kind`(`K_CODE`, `K_IN`, `K_OUT`) and their own plan/commit. 
- that way `match()` doesnt need to know about them at all 
- an input node is just a neighbor thats always writing and output node is one always reading. 
- neighbour wiring is done both ways. same as grid. 
- `vm_tick` list now has grid nodes + IO nodes(`nlist`), so one loop runs all of em
- stream data is pointer into `Puzzle`, not a copy. 
- output keeps going after first wrong value but only ifrst mismatch is remembered (`badat`, `badgot`). enuf for a nice error message. 
- `MOV UP, DOWN` is 2 cycles per number (read, write). 
- pass thru on puzzle 0 is 12 cycles for 6 numbers. might care when scoring.


```bash
puzzle: pass (1x1)

cycle 1
   0    0 - | 
in0 1/6 out1 0/6

cycle 2
   0    0 - | 
in0 1/6 out1 1/6

cycle 3
   0    0 - | 
in0 2/6 out1 1/6

cycle 4
   0    0 - | 
in0 2/6 out1 2/6

cycle 5
   0    0 - | 
in0 3/6 out1 2/6

cycle 6
   0    0 - | 
in0 3/6 out1 3/6

cycle 7
   0    0 - | 
in0 4/6 out1 3/6

cycle 8
   0    0 - | 
in0 4/6 out1 4/6

cycle 9
   0    0 - | 
in0 5/6 out1 4/6

cycle 10
   0    0 - | 
in0 5/6 out1 5/6

cycle 11
   0    0 - | 
in0 6/6 out1 5/6

cycle 12
   0    0 - | 
in0 6/6 out1 6/6

solved in 12 cycles

```
---
**15/12/2026 - ฅ^•ع•^ฅ**

(half it it was done yesterday)
- `Machine` = w x h grid of nodes (max 4x3)
- `mach_init` makes nodes and wires neighbours up down left right
- `mach_load` will parse src txt into one node
- `mach_tick` will run 1 cycle for grid and bump `cycles`
- `mach_reset` puts every node back to start without disturbing wiring or code. 
- nodes are stored in array, row by row so node at (x,y) is `nodes[y * w + x]` (see `mach_at(m, x, y)`)
- used a `list[]` of pointers cuz `vm_tick` takes a list
- also `--net cycles file..` still works bur irs 1 row machine now. so its max 4 nodes(was 8)
- new `--grid wxh cycles file` loads files row by row. file called `-` means leave node empty
- also splitted `node_init` into `node_reset` + `node_init`. reset will put regs back, init also clears the neighbour. reset cant clear neighbours or the grid would lose its wiring.
- WAIT I DONT THINK WE HAVE A DEADLOCK DETECTION EITHER. added to todolist. 
- writing to side with no neighbor (like top row MOV 1, UP) blocks forever. 
- `mach_init` has to set `prog.count = 0` on every node, cuz `node_init` doesnt touch the program and stack `Machine` is full of garbage. forgetting this will make empty nodes run random instructions. 
--- 

**13/12/2026 - ૮( •᷄ ࡇ •᷅ )**

- ports work `UP`, `DOWN`, `LEFT`, `RIGHT`, `ANY`, `LAST` and `NIL`
- read block until neighbour writes to it
- write block until neighbour reads it
- `ANY` takes whichever last neighbour is ready
- `LAST` is port `ANY` used most recently. if not one yet, acts like `NIL`
- also removed `node_step()`. `vm_tick(list, count)` runs whole bunch of nodes one cycle
- `--run` in main replaced by `--net cycles file` which wires file in row
- node i's `RIGHT` is node i+1, node i+1's LEFT is node i. 
- single file will work too
- **using three phases** because if node 0 ran then node 1, 
node 1 would see node 0's write from same tick but not vice versa. 
- result would depend on array order. so tick is ([8289 who??](https://datasheet4u.com/download/493146/D8289.html))
        - **plan: ** node looks at its instr and decide
                        - read port X
                        - write V to port Y
                        - just run
        - **match: ** pair up reader with writer facing each other
        - **commit: all finish. matched reader get value, matched writer move on. blocked node just sit.**
        - nothing in plan can see what commit does so order wont matter

---

**12/12/2026 - ₍ᐢ. _ .ᐢ₎**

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

**11/12/2026 - ˶(ˆ ꒳ ˆ)˵**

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

![alt text](img/chat.png)