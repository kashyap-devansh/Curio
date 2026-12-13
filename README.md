<div align="center">

<h1>🔮 Curio</h1>
<h3>A Statically Typed Interpreted Programming Language, Built From Scratch in C</h3>

<p>
  <img src="https://img.shields.io/badge/C-GCC%208+-00599C?style=flat-square&logo=c&logoColor=white" alt="C" />
  <img src="https://img.shields.io/badge/Version-0.13.2-8b5cf6?style=flat-square" alt="Version 0.13.2" />
  <img src="https://img.shields.io/badge/License-MIT-22c55e?style=flat-square" alt="MIT License" />
  <img src="https://img.shields.io/badge/Platform-Windows%20%7C%20macOS%20%7C%20Linux-64748b?style=flat-square" alt="Platform" />
  <img src="https://img.shields.io/badge/Status-Active-22c55e?style=flat-square" alt="Active" />
  <img src="https://img.shields.io/badge/Dependencies-Zero-f97316?style=flat-square" alt="Zero Dependencies" />
</p>

<p>
  <strong>Curio</strong> is a fully self-contained statically typed interpreted programming language written entirely in C.<br/>
  It features an English-like syntax with explicit block terminations, a direct-dispatch execution model,<br/>
  and a custom symbol table — with no external libraries, parser generators, or runtime dependencies.
</p>

</div>

---

## Table of Contents

- [Overview](#overview)
- [Architecture](#architecture)
- [Features](#features)
- [Type System](#type-system)
- [Syntax Reference](#syntax-reference)
- [Project Structure](#project-structure)
- [Getting Started](#getting-started)
- [Design Decisions](#design-decisions)
- [Current Limitations](#current-limitations)
- [Roadmap](#roadmap)
- [License](#license)

---

## Overview

Curio is built **100% from scratch in C** — no LLVM, no Flex, no Bison. Every layer of the language is a custom, hand-written implementation:

- **Hand-rolled Tokenizer** — A finite-state machine lexer processes source code line-by-line, emitting a structured stream of typed `Token` structs with no regular expression engine involved.
- **Direct-Dispatch Execution Model** — Curio deliberately avoids building an Abstract Syntax Tree. A central dispatcher matches the leading token of each statement to its handler and executes immediately — a lean, transparent model ideal for studying bare-metal text-to-action translation.
- **Custom Symbol Table & Memory Model** — Variables are managed via linearly allocated arrays simulating a bounded frame environment, with no heap allocator or garbage collector involved.
- **Block Jumps Found at Load** — When the program is loaded, Curio finds once where every `if`, `else`, `while` and `repeat` block ends (`endif`, `endwhile`, `endrepeat`). At runtime a false condition, a finished loop, `break` and `continue` jump straight there.
- **Strict Static Typing** — All types are resolved at declaration time, eliminating dynamic coercion bugs and preserving runtime safety throughout execution.
- **Zero External Dependencies** — Not a single third-party parsing or runtime library.

---

## Architecture

A raw `.cuo` script is transformed into executed operations through a clean, linear pipeline:

```
  .cuo Source File
        │
        ▼
  ┌─────────────┐
  │   main.c    │  Opens the script file, drives line-by-line execution
  └──────┬──────┘
         │
         ▼
  ┌──────────────────┐
  │   Tokenizer      │  Lexes each line → typed Token array
  │   tokenizer.c    │  (keywords, identifiers, literals, operators, block markers)
  └──────┬───────────┘
         │
         ▼
  ┌──────────────────┐
  │   Interpreter    │  Direct-dispatch execution — no AST; central dispatcher
  │   interpreter.c  │  matches the leading token of each statement to its handler
  └──────┬───────────┘
         │
         ├──────────────────────────┬──────────────────────────┐
         ▼                          ▼                          ▼
  ┌─────────────────┐   ┌──────────────────────┐   ┌──────────────────┐
  │  Assignment     │   │  Control Flow        │   │  Symbol Table    │
  │  assignment.c   │   │  control_flow.c      │   │  symbol_table.c  │
  │                 │   │                      │   │                  │
  │  Variable state │   │  if/else, while,     │   │  Linearly        │
  │  mutation and   │   │  repeat; forward-    │   │  allocated       │
  │  type checking  │   │  scan block resolver │   │  variable frame  │
  └─────────────────┘   └──────────────────────┘   └──────────────────┘
         │
         ▼
  ┌──────────────────┐
  │  Error System    │  Line-level diagnostic reporting with descriptive messages
  │  error.c         │
  └──────────────────┘
```

---

## Features

### Static Type System
All variables are explicitly declared with `make` and assigned with `set`. Type mismatches are caught and reported immediately — no implicit coercion.

### Control Flow
Full conditional branching and bounded / conditional iteration, all with explicit unambiguous terminators:

- `if / else / endif`
- `while ... do / endwhile`
- `repeat <n> times / endrepeat`
- `break` and `continue` inside any loop body

### Input & Output
- `print` — writes to stdout; supports inline variable interpolation via `{varname}` syntax and `<nl>` as a newline escape
- `take` — reads typed input from stdin directly into a declared variable

### Comments
Single-line comments are supported using the `#` prefix. Everything after `#` on a line is ignored by the tokenizer.

```
# This is a comment
make whole age     # inline comment
set age = 25
```

### String Interpolation
Variables are embedded directly in string literals using `{curly brace}` syntax — no format specifiers or concatenation operators needed. The braces also take any expression:

```
print "{name} is {age} and next year {age + 1}<nl>"
print "half of {n} is {n / 2}, even: {n % 2 == 0}<nl>"
```

### Arithmetic
Full arithmetic expressions for `whole` and `real` with `+`, `-`, `*`, `/`, `%`, unary `-` and brackets, following the usual precedence (`*` `/` `%` before `+` `-`, left to right):

```
set x = (a + 1) * 2 - b % 3
```

Comparisons (`<`, `>`, `<=`, `>=`, `==`, `!=`) and logic (`and`, `or`, `not`, `true`, `false`) work in the same expressions, from lowest to highest priority `or`, `and`, comparisons, then the math. `not` flips only the value right after it: `not a == b` is `(not a) == b`, so write `not (a == b)` to flip a comparison. `and` and `or` stop as soon as the answer is known. The symbols `&&`, `||` and `!` work too and mean exactly the same:

```
set ok = n != 0 and total / n > 10 or not strict
```

Strings join with `+` and compare with `==`, `!=`, `<`, `>`, `<=`, `>=` inside any expression:

```
set greeting = "Hi " + name + "!"
if name == "dev" and age > 18 then
```

The same expressions work as `if`, `while` and `repeat` conditions (a `real` repeat count is rounded down):

```
if a % 2 == 0 and a > 10 then
while i * 2 < n and not done do
repeat (n + 2) * 2 times
```

A recursive descent parser builds every `set`, `if`, `while` and `repeat` line into a tree once, when the program is loaded, so lines inside loops are only calculated, never parsed again. Short and long lines go through the same parser, so they always behave the same. On a `whole` variable, whole values use whole number math (`7 / 2 * 2` is `6`), real values are kept as they are, and the result is cut toward 0 at the end (`7 * 2.5` is `17`).

A `symbol` works as its character code in math and comparisons (`'a'` is 97):

```
set next = letter + 1
if letter >= 'a' and letter <= 'z' then
```

---

## Type System

| Curio Type | Declaration | Assignment | C Storage |
|------------|-------------|------------|-----------|
| Integer | `make whole age` | `set age = 25` | `int` |
| Floating Point | `make real pi` | `set pi = 3.14` | `double` |
| Character | `make symbol grade` | `set grade = 'A'` | `char` |
| String | `make string name` | `set name = "Alice"` | `char[]` |
| Boolean | `make bool active` | `set active = true` | `int` (mapped) |

---

## Syntax Reference

All logic blocks require explicit termination markers. Comments use the `#` prefix.

```
# ════════ VARIABLES ════════════════
make whole age
set age = 25

make real score
set score = 91.5

make string name
set name = "Alice"

make bool active
set active = true

# ════════ OUTPUT & INPUT ════════════
print "Hello, {name}!<nl>"

make string input
take string input
print "You entered: {input}<nl>"

# ════════ CONDITIONALS ══════════════
if age > 18 then
    print "Access granted.<nl>"
else
    print "Access denied.<nl>"
endif

# ════════ WHILE LOOP ════════════════
make whole i
set i = 3

while i > 0 do
    print "Countdown: {i}<nl>"
    set i = i - 1
endwhile

# ════════ REPEAT LOOP ═══════════════
repeat 5 times
    print "Polling...<nl>"
endrepeat

# ════════ EXPRESSIONS ═══════════════
make whole bonus
set bonus = (age + 10) * 2 - age % 3
if age > 18 and not (name == "Bob") or score >= 90 then
    print "{name} gets {bonus / 2} points<nl>"
endif

# ════════ LOOP CONTROL ══════════════
while active == true do
    print "Running...<nl>"
    break
endwhile
```

---

## Project Structure

```
curio/
├── examples/
│   ├── demo.cuo              # Full syntax demonstration script
│   └── hello.cuo             # Looping and standard I/O example
│
├── include/
│   ├── assignment.h          # State mutation declarations
│   ├── control_flow.h        # Branching and looping logic declarations
│   ├── error.h               # Error handling definitions
│   ├── interpreter.h         # Dispatcher declarations
│   ├── parser.h              # Expression tree nodes and parser declarations
│   ├── program.h             # Loaded program lines
│   ├── symbol_table.h        # Variable environment tracking
│   └── tokenizer.h           # Lexical analysis rules and Token definitions
│
├── src/
│   ├── assignment.c          # Variable assignment and type validation
│   ├── control_flow.c        # if/else, while, repeat — jump to block ends found at load
│   ├── error.c               # Error formatting and diagnostic output
│   ├── interpreter.c         # Primary direct-dispatch execution loop
│   ├── main.c                # Entry point and file I/O
│   ├── parser.c              # Recursive descent expression parser and tree evaluation
│   ├── program.c             # Loads the file once and builds every expression tree
│   ├── symbol_table.c        # Linear frame allocation and variable lookup
│   └── tokenizer.c           # Finite-state machine string tokenization engine
│
├── tests/
│   ├── run.sh                # Runs every test and compares with its .expected output
│   ├── *.cuo, *.expected     # Programs and the output they must print
│   └── errors/               # Programs that must stop with a specific error
│
├── LICENSE
└── README.md
```

---

## Getting Started

### Prerequisites

A standard C compiler: `gcc` (GCC 8+), `clang`, or MSVC. No libraries or package managers required.

### Clone

```bash
git clone https://github.com/kashyap-devansh/curio.git
cd curio
```

### Compile

```bash
gcc src/*.c -I include -o curio -O3 -Wall
```

### Run the Tests

```bash
tests/run.sh
```

It builds Curio, runs every program in `tests/` and `examples/`, and compares what it prints with the `.expected` file next to it.

### Check the Version

```bash
./curio --version
```

Every release and what changed in it is listed in [CHANGELOG.md](CHANGELOG.md).

### Run a Script

```bash
# Unix / macOS / Linux
./curio examples/demo.cuo

# Windows
.\curio examples/demo.cuo
```

### Example

```
make string name
make whole score

set name = "Alice"
set score = 87

print "Student: {name}<nl>"
print "Score:   {score}<nl>"

if score >= 90 then
    print "Grade: A<nl>"
else
    if score >= 75 then
        print "Grade: B<nl>"
    else
        print "Grade: C<nl>"
    endif
endif

make whole countdown
set countdown = 3

while countdown > 0 do
    print "Countdown: {countdown}<nl>"
    set countdown = countdown - 1
endwhile

print "Done.<nl>"
```

**Output:**

```
Student: Alice
Score:   87
Grade: B
Countdown: 3
Countdown: 2
Countdown: 1
Done.
```

---

## Design Decisions

**Why direct-dispatch instead of an AST?**
Direct-dispatch enabled rapid, focused development of a fully functional linear execution pipeline. AST generation introduces non-trivial memory allocations and complex tree-node management — deliberately deferred to keep the initial architecture lean and debuggable.

**Why explicit block terminators?**
C-style braces complicate the lexical grammar. Explicit tokens like `endif` and `endwhile` make every block end easy to find when the program is loaded, and eliminate all ambiguity in nested control structures.

**Why static typing?**
Statically resolving types at declaration time eliminates dynamic coercion bugs and preserves runtime safety — a deliberate contrast to the permissive typing found in languages like PHP or JavaScript.

**Why C as the host language?**
Implementing in C forces direct engagement with memory layout, string handling, and pointer arithmetic. Every design decision becomes visible and intentional — there is no managed runtime to hide behind.

---

## Current Limitations

Curio is intentionally scoped at this stage:

- No user-defined functions or call stacks
- Quotes can't be written inside `{ }` in `print`, because `"` ends the print text: compare with a string variable instead
- No bytecode compiler or virtual machine
- Variables are statically scoped without runtime reallocation
- Limited standard library
- Line-level error diagnostics only — no column precision yet

---

## Roadmap

Upcoming development will focus on deeper architectural rigor:

- **Arrays** — indexed variables built on the expression parser (`marks[i - 1]`)
- **User-defined Functions** — frame allocation, parameter passing, and properly scoped variable environments
- **Bytecode Compiler & VM Stack** — intermediate representation for improved performance and cross-platform portability
- **Enhanced Diagnostics** — column-level precision, stack traces, and richer error context messages

---

## License

This project is licensed under the **MIT License** — see the [LICENSE](LICENSE) file for details.

---

<div align="center">
  <sub>Developed to practically explore language design and interpreter architecture in C.</sub>
</div>