# Mini-C Compiler

COSC 375 term project: `mcc`, a C++17 compiler for Mini-C that emits RV32IM
assembly for RARS. Build with `make` in the repository root; the language
specification and LL(1) grammar are in [`docs/grammar.md`](docs/grammar.md).

Modes: `--tokens`, `--ast`, `--check`, `--ir`, `--run-ir`, `--tables`, and
`mcc prog.mc -o prog.s`. Errors stop at the first one: `error: line N:` on
stderr, exit status 1.

## Design

Phases: Lexer -> Parser -> Type Checker -> IR -> RISCV

### Lexer

`src/lexer/` is a hand-written DFA-like loop: `skipTrivia()` handles whitespace
and `//` / `/* */` comments while tracking line numbers, and `scanToken()`
consumes the longest match using keyword and operator lookup tables. Tokens
(`src/token.*`) carry line, kind and (for identifiers and numbers) value;
numeric literals are normalised with `std::stoi`, overflow is a lexical error,
and an `EOF` token closes the stream.

### Parser

The AST is one generic `Node` type (`src/node.h`): a `Symbol`
(`variant<NonTerminal, Terminal>` from `src/symbol.h`), child `Node*` owned by
the parent, the source line, and the terminal token when applicable. The parser
(`src/parser/parser.cpp`) is hand-written recursive descent with one function
per nonterminal of the LL(1) grammar in `docs/grammar.md`; the dangling `else`
is resolved by priority in `parseElsePart`. This uniform node shape keeps the
S-expression printer and the later phases simple.

### Type Checker

`STable<T>` (`src/stable.h`) is a stack of `unordered_map`s with `bind`,
`lookup`, `enter` and `exit`, giving shadowing for free. The checker
(`src/typechkr/`) keeps separate function and variable tables, collects all
function signatures first so calls may precede definitions, then checks bodies
and enforces the type rules and the conservative "every function returns"
rule. Declaration initialisers are checked before the name is bound.

### IR

`src/ir/` defines atoms (variable or literal) and eight instructions:
`LABEL`, `MOVE`, `NEG`, `BIN`, `CALL`, `IF`, `GOTO`, `RETURN`. Translation gives
each source variable a fresh IR name through a scoped table, so shadowing
cannot collide; `transCond` implements short-circuit `&&`/`||`/`!` and converts
booleans used as values to `0`/`1`. The interpreter resolves names to frame
slots and labels to indices once, then runs `main` recursively. Arithmetic is
done on unsigned 32-bit values to avoid C++ UB, with `INT_MIN / -1` handled
separately.

### RISCV

`src/codegen/codegen.cpp` performs no register allocation: every IR variable
gets a slot at `-12 - 4*i (s0)`, with parameters first. Frame size is
`8 + 4*num_vars`, rounded up to a multiple of 16; only `ra` and `s0` are saved
across calls, arguments go in `a0`–`a7`, and results come back in `a0`. An `IF`
branches only to an adjacent scratch label and then jumps with `j` to the real
targets, avoiding the short range of conditional branches. Labels are prefixed
with the function name so they cannot clash with RARS names or each other.
`print`/`read` use syscalls 1+11 and 5.

## What works

The compiler handles the full language: lexical errors, comments, longest
match, LL(1) parsing, precedence/associativity, scoped symbols, all type rules,
forward calls and recursion, short-circuit IR, a working interpreter, and
RV32IM assembly that passes the local RARS tests. `python3 tests/run_tests.py`
reports **146 passed, 0 failed, 0 skipped** across all five parts.

## What does not

* Detailed error text is disabled (`DETAILED_ERRORS` in `src/util.h`), so only
  `error: line N:` is printed.
* Trees, tokens and IR programs use raw owning pointers with manual `delete`.
* No extra credit was attempted (register allocation, optimisations, arrays).

## What I would do differently

1. Use `std::unique_ptr` for AST children and RAII for tokens/programs instead
   of manual `delete`.
2. Decorate expressions with their types during checking so the IR and code
   generator never need to re-infer them.
3. Enable detailed error messages (or expose them as a flag) and write out the
   LL(1) proof in `docs/grammar.md`.
4. Add liveness analysis and graph-colouring register allocation, then constant
   folding/propagation and jump-to-jump elimination; measure with RARS `-meic`
   instruction counts (notes in [`TODO.md`](TODO.md)).
5. Add CI running `make` and `tests/run_tests.py` on every push/tag, and always
   build in the grading container before a deadline.

Personally:

1. Avoid this convoluted class structure that I originally made and
   dont want to refactor. Instead, I would have a factory design pattern directly 
   mirroring the pipeline Lexer -> Parser etc. above to where I can call 
   Compiler.runLexer().runParser() etc. with one output depending on where I stop.
2. I didn't really like the manual recursive descent style parser, I think it
   would be nicer to store everything in the grammar like I did then call the tables
   like we learned in class. (originally I did this, but it wasn't what we were
   supposed to, so I went to the manual recursive-descent style). TBH I'd rather the 
   data of the grammar/type checker/IR not be in code and instead be in data exclusively but
   that may be too ambitious.
3. I think the NonTerminal/Terminal system is really bad but it's hard to explain
   why...I think it's just cause I use the same tokens originally from the Lexer up
   until the IR under Terminals.
4. Would've liked to make it compile to x86 in addition to RISCV so I can run it
   as a binary on bare metal. I think that would be fun.
