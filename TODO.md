# Optimizations

## Liveness
- keep track of registers that you are using and will use soon then
  choose to not load into those registers
- do it on the IR level
- two vars can share the same register if they are not live at the same time

1. A variable is live at the start of an istruction: generation
2. dead at the start of an instruction that assigns it without also using it 
   as an operand-> kills
3. and 4 -> propagation

gen\[i\] -> 
kill\[i\]

translate to graph where nodes are variables and edges are active at the same time
graph coloring stuff
stack, simplify then select

add M\[address_a\] := ... for each spilled variable
and each spilled variable is renamed to xi where x is the variable name
and i is the instruction (index).

## Data flow analysis 
collect information from a whole function: approximate values, whether a value
is used later, whether code can run at all

(pre processing) mark then, mark else: labels always have gotos or conditionals
beforehand

constant propagation
t3 := t1 -> t3 := 4 (t1 is 4)

folding:
t2 := t3 * t4 -> t2 := 12 (4 and 3)

where k are constants:
k1 binop k2 -> k
- k1 -> k
if k1 relop k2 then l1 else l2 -> goto l1 or goto l2

README
- see project
- tree picture/graphics
- how to build
- architecture
- Lay out mini c spec (under doc/, link in readme)
