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

