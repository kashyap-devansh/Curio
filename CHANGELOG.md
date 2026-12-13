# Changelog

All notable changes to Curio are listed here, newest first.

Curio uses [Semantic Versioning](https://semver.org): `MAJOR.MINOR.PATCH`.

- **MAJOR** goes up when old `.cuo` programs could stop working.
- **MINOR** goes up when something new is added and old programs still work.
- **PATCH** goes up for bug fixes only.

While the version starts with `0.`, Curio is still young and its syntax may change between minor versions.

Check which version you have with:

```bash
./curio --version
```

---

## [0.13.2] - 2026-12-14

### Changed
- `if`, `else`, `while` and `repeat` jump straight to the end of their block: where every block ends is found once, when the program is loaded, instead of being searched line by line every time. Every speed test is now faster than with the old handlers of 0.12.1 (simple loop 0.067 s against 0.070 s, `while` + `if` loop 0.062 s against 0.083 s).
- A missing `endif` or `endwhile` is reported at the `if` or `while` line instead of the last line of the file.

### Fixed
- `break` or `continue` in a `repeat` stopped at the first `endrepeat`, so with another `repeat` after it inside the loop, the rest of the loop ran once more by mistake.

## [0.13.1] - 2026-12-14

### Changed
- Short lines are almost as fast as with the old handlers again: a simple 3,000,000-pass loop takes 0.076 s (0.13.0: 0.093 s, 0.12.1: 0.071 s), and a math-heavy loop 0.104 s (0.13.0: 0.121 s, 0.12.1: 0.179 s). An operator skips its type checks after they passed once, `set` no longer sets up a text buffer for number targets, and `while` checks its condition's type once instead of on every pass.

## [0.13.0] - 2026-12-14

### Added
- Tests: `tests/run.sh` builds Curio, runs every program in `tests/`, `tests/errors/` and `examples/`, and compares what it prints (and its exit code) with the `.expected` file next to it.
- Symbols in expressions: a symbol works as its character code (`'a'` is 97), so `set c = c + 1` is the next letter, `if c >= 'a' and c <= 'z' then` works, and a symbol variable can take any number result.

### Changed
- Every `set`, `if`, `while` and `repeat` line now goes through the expression parser, short or long, so they all behave the same way. The old fixed-shape handlers chosen by counting tokens are removed (about 1,900 lines).
- A `whole` target keeps real values in its math and cuts the result toward 0 at the end: `set a = a * 2.5` with `a = 7` is 17 (it was 14 in long lines). `%` with a real value gives `E-TYPE-REAL-MODULO`.
- Short lines are 5-20% slower than with the old handlers, long expressions are about 30% faster.

### Fixed
- `if true then`, `if b && true then` and `while true do` failed with `E-LOGICAL-INVALID-OPERAND`.
- `set c = c + 1` on a symbol failed with "Variable "1" is not defined".
- Text mixed with numbers gave a made-up answer instead of an error: `set b = s == 5`, `set a = "x" + "y"`, `set s = 3 + 3` (gave "33").
- Lines with a value of the wrong type said a variable "is not defined" (`set a = s * 2`, `set s = a + 1`); they now give the right type error.

## [0.12.1] - 2026-12-14

### Changed
- `not` now works exactly like `!`: it flips only the value right after it. `not a == b` means `(not a) == b`, and `not (a == b)` flips the whole comparison. In 0.12.0, `not` was weaker than comparisons, so `not a == b` meant `not (a == b)`.

## [0.12.0] - 2026-12-14

### Added
- `and`, `or` and `not` as words, next to `&&`, `||` and `!`: `if age > 18 and not banned or admin then`. `and` and `or` are exactly `&&` and `||`. `not` works like Python's: it is weaker than comparisons, so `not a == b` means `not (a == b)`, while `!a == b` still means `(!a) == b`.

### Fixed
- `make` accepted anything as a variable name, like `make whole if`, `make whole 5` or `make whole "x"`. A name must now start with a letter or `_` and can't be a keyword (now including `and`, `or` and `not`), otherwise `make` gives the new error `E-NAME-INVALID`.

## [0.11.0] - 2026-12-14

### Added
- Strings in expressions: `+` joins any number of strings (`set s = "Hi " + name + "!"`), and strings can be compared with `==`, `!=`, `<`, `>`, `<=`, `>=` inside any longer expression or condition (`if name == "dev" && age > 18 then`).
- Expressions inside `print` braces: `print "{a + 1}"`, `print "{s + t}"`, `print "{a > 5 && b}"`. Whole results print without decimals, and a plain variable name works as before.

### Fixed
- `repeat r times` with a `real` variable failed with "Variable r is not defined". A `real` count is now rounded down (2.9 runs 2 times), and a string or bool count gives `E-TYPE-REPEAT-NON-NUMERIC`.
- `repeat r * 2 times` and `repeat (r * 2) times` now give the same count: every `repeat` with math calculates the count first and rounds the result down.

## [0.10.0] - 2026-12-14

### Added
- `if`, `while` and `repeat` accept any expression as their condition or count, with the same math, comparisons, logic and brackets as `set`. For example `if a % 2 == 0 && a > 10 then`, `while i * 2 < n && !done do` and `repeat (n + 2) * 2 times`.
- These conditions are built into a tree when the program is loaded, so a mistake like a missing `)` is reported before the program starts. `while` recalculates its condition on every pass, `repeat` calculates its count once.

### Changed
- A condition that is not true/false (`if a + 1 > 2 then` is fine, `while a + 1 * 2 do` is not) gives `E-SYNTAX-IF-BOOL-INVALID` or `E-SYNTAX-WHILE-INVALID-CONDITION`, and a repeat count that is true/false gives `E-TYPE-REPEAT-NON-NUMERIC`.
- The short forms, including string comparisons like `if name == "dev" then`, work exactly as before.

## [0.9.0] - 2026-12-14

### Added
- Comparisons and logic in `set` expressions: `<`, `>`, `<=`, `>=`, `==`, `!=`, `&&`, `||`, `!`, `true` and `false`, mixed freely with the math and brackets. For example `set b = a % 2 == 0 || a > 10 && !c`. The priority, from lowest to highest, is `||`, `&&`, comparisons, `+ -`, `* / %`.
- `&&` and `||` stop as soon as the answer is known, so `set ok = n != 0 && 10 / n > 1` does not divide by zero when `n` is 0.

### Changed
- Type checks for expressions: math on a bool (`true + 1`), a true/false result into a `whole` or `real`, and a number result into a `bool` each give a type error. `%` works inside a comparison when both values are whole numbers.
- Clearer messages when an expression result is assigned to a `string` or `symbol`.

## [0.8.0] - 2026-12-14

### Added
- Real arithmetic in `set`: any mix of `+`, `-`, `*`, `/`, `%`, unary `-` and brackets, with the usual precedence. For example `set x = (a + 1) * 2 - b % 3`. Before, only one operator was allowed (`set x = a + b`).
- A recursive descent parser (`parser.c`) builds each expression into a tree once, when the program is loaded. Lines inside loops are only calculated, not parsed again.
- New errors: `E-PARSE-EXPECTED-VALUE`, `E-PARSE-MISSING-RPAREN`, `E-PARSE-UNEXPECTED-TOKEN` and `E-PARSE-TOO-MANY-NODES`. A wrong expression is reported before the program starts running.

### Changed
- `(` and `)` are now tokens. Before, they were silently skipped, so `(1 + 2) * 3` was read as `1 + 2 * 3`.
- Longer `set` lines that are not number math (for example `set s = "a" + "b" + "c"` or `set b = a < 5 && c`) now give a parser error instead of `E-SYNTAX-COMPLEX-EXPRESSION`. They did not work before either.

## [0.7.0] - 2026-12-13

### Added
- A variable can now be joined with a string written in quotes on its right side: `set t = s + "!"`. Before, this always stopped with `E-SYNTAX-COMPLEX-EXPRESSION` because of a typo in the check.

### Changed
- About 2x faster on loops. Each variable name in the code now remembers which variable it is after the first time its line runs, so a line inside a loop no longer searches the variable table on every pass.
- Tokens are passed to functions by pointer instead of being copied every time.

## [0.6.1] - 2026-12-13

### Fixed
- Going over a limit no longer overflows memory (which could crash Curio or silently corrupt data). Curio now stops with a clear error instead:
  - `E-FILE-LINE-TOO-LONG`: a line has more than 499 characters. Before, a longer line was silently cut into two lines.
  - `E-TOKEN-TOO-MANY-TOKENS`: a line has more than 199 words, numbers and symbols.
  - `E-TOKEN-TOO-LONG`: a string, name or number has more than 99 characters.
- Building with `-Wall` no longer shows 39 `-Wswitch` warnings.

### Note
- Strings longer than 99 characters, like a long `print "..."`, now give `E-TOKEN-TOO-LONG`. Before, they could seem to work while writing past the end of their memory. Split a long message into several `print` lines.

## [0.6.0] - 2026-12-13

### Added
- `curio --version` (or `-v`) prints the version and release date.
- This changelog.

### Fixed
- `if a && b then ... else ... endif`: when the condition was false, the `else` part never ran and the lines after `endif` were skipped too.
- A missing `endif` after `if a && b then` is now reported as a missing `endif` instead of a missing `then`.
- `bool` variables were always read as `false` inside `set` with `&&`, `||`, `!`, `==` and `!=`. For example, `set f = g || h` gave `false` even when `g` was `true`.

## [0.5.0] - 2026-12-13

### Added
- A minus sign before a variable: `set x = -a` (for `whole` and `real` variables).
- Subtraction without spaces: `set x = 10-3`, `set x = a-3` and `set x = a -3` now work. Before, `-3` was always read as a negative number, so these failed.
- `repeat 4-2 times` works for the same reason.

### Fixed
- Comments now work everywhere, as the README always said: indented comments, comments inside loops and comments after code (`set age = 25   # the age`). Before, only a `#` at the very start of a line outside loops worked; anywhere else the comment text could run as code or break the line.

### Changed
- About 2.5x faster than 0.4.0:
  - numbers are converted from text once, when the program is loaded;
  - each variable is looked up only once per statement;
  - the kind of each `set` line is worked out once, when the program is loaded.

## [0.4.0] - 2026-12-13

### Changed
- Much faster: a loop that took 1.8 s in 0.3.0 now takes 0.09 s (about 20x).
  - Variables are stored in a hash table, so finding one takes the same time with 5 or 500 variables.
  - The whole file is read and tokenized once at the start. Loops no longer re-read and re-tokenize their lines on every pass.
  - Lines are passed to the interpreter by pointer instead of being copied.
- The source code uses clear names (`left_number`, `line_tokens`, `loop_start`, ...) instead of short ones (`v1`, `t`, `while_pos`, ...).

### Added
- New error `E-RUNTIME-OUT-OF-MEMORY` if a program is too big to load.

## [0.3.0] - 2026-12-12

### Changed
- All variables are kept in one table instead of one table per type.
- A program can declare up to 500 variables of any mix of types. Before, each type had a fixed limit of 100, and going over it crashed the interpreter.

### Added
- New error `E-RUNTIME-TOO-MANY-VARIABLES` when the 500-variable limit is reached.

### Fixed
- `set f = ! x`, `set f = a && b` and `set f = a || b` crashed the interpreter.
- `take bool` could overwrite the memory next to the variable.
- `set t = s + t` (adding a string to itself) gave the wrong result.
- Two memory errors in comparisons that could give wrong results.

## [0.2.0] - 2026-05-23

### Added
- Comments: a line starting with `#` is ignored. Before, a `#` line was read as code: `# print "hi"` printed `hi`, and `# set the score` stopped with an error.
- Comment syntax added to the README.

## [0.1.1] - 2026-03-09

### Fixed
- The `.cuo` extension check is stricter: a file like `test.cuo.txt` is no longer accepted.

## [0.1.0] - 2026-03-02

First release.

### Added
- Five types: `whole`, `real`, `symbol`, `string` and `bool`.
- Declaring and assigning variables: `make` and `set`.
- Arithmetic (`+ - * / %`), comparisons (`== != > < >= <=`) and logic (`&& || !`).
- Output with `print`, including `{variable}` interpolation and escapes like `<nl>`.
- Input with `take`.
- Control flow: `if / else / endif`, `while ... do / endwhile`, `repeat <n> times / endrepeat`, `break` and `continue`.
- Clear error messages with an error code and line number.
- The MIT License and the README.

[0.13.2]: https://github.com/kashyap-devansh/Curio/releases/tag/v0.13.2
[0.13.1]: https://github.com/kashyap-devansh/Curio/releases/tag/v0.13.1
[0.13.0]: https://github.com/kashyap-devansh/Curio/releases/tag/v0.13.0
[0.12.1]: https://github.com/kashyap-devansh/Curio/releases/tag/v0.12.1
[0.12.0]: https://github.com/kashyap-devansh/Curio/releases/tag/v0.12.0
[0.11.0]: https://github.com/kashyap-devansh/Curio/releases/tag/v0.11.0
[0.10.0]: https://github.com/kashyap-devansh/Curio/releases/tag/v0.10.0
[0.9.0]: https://github.com/kashyap-devansh/Curio/releases/tag/v0.9.0
[0.8.0]: https://github.com/kashyap-devansh/Curio/releases/tag/v0.8.0
[0.7.0]: https://github.com/kashyap-devansh/Curio/releases/tag/v0.7.0
[0.6.1]: https://github.com/kashyap-devansh/Curio/releases/tag/v0.6.1
[0.6.0]: https://github.com/kashyap-devansh/Curio/releases/tag/v0.6.0
[0.5.0]: https://github.com/kashyap-devansh/Curio/releases/tag/v0.5.0
[0.4.0]: https://github.com/kashyap-devansh/Curio/releases/tag/v0.4.0
[0.3.0]: https://github.com/kashyap-devansh/Curio/releases/tag/v0.3.0
[0.2.0]: https://github.com/kashyap-devansh/Curio/releases/tag/v0.2.0
[0.1.1]: https://github.com/kashyap-devansh/Curio/releases/tag/v0.1.1
[0.1.0]: https://github.com/kashyap-devansh/Curio/releases/tag/v0.1.0
