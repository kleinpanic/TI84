# TI84

A TI-84-style calculator for Linux, written in C with SDL2: a clickable keypad and a screen that evaluates arithmetic and trig/log expressions.

[![CI](https://github.com/kleinpanic/ti84/actions/workflows/ci.yml/badge.svg)](https://github.com/kleinpanic/ti84/actions/workflows/ci.yml)

This is an early-stage project. It draws the TI-84 keypad, but only part of it works yet (see [What works](#what-works)). `TODO.md` holds the plan for a full rewrite toward a complete TI-84 Plus emulator.

## Requirements

- A C compiler (gcc or clang) and `make`
- SDL2 and SDL2_ttf development headers
- The DejaVu Sans Bold font at `/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf` (the path is hard-coded in `src/sdl_engine.c`)

On Debian/Ubuntu:

```sh
sudo apt install build-essential libsdl2-dev libsdl2-ttf-dev fonts-dejavu-core
```

## Build and run

```sh
make          # builds ./TI84
./TI84
make test     # headless test of the expression evaluator (no display needed)
make clean
```

`make WERROR=1` turns warnings into errors, which is what CI uses.

## What works

**Mouse**: click the on-screen keys.

| Key | Does |
|---|---|
| `0`–`9`, `.`, `+`, `-`, `*`, `/`, `^`, `(`, `)` | Type into the current line |
| `(-)` | Negation (shown as `neg`) |
| `SIN`, `COS`, `TAN`, `log`, `ln` | Insert `sin(`, `cos(`, `tan(`, `log(`, `ln(` |
| `x^2`, `X^-1` | Insert `^2`, `^neg1` |
| `Enter` | Evaluate the line; the result is shown right-aligned with two decimals |
| `DEL` | Delete the last character |
| `CLEAR` | Clear the screen |
| `OFF` / `ON` | Blank or restore the display |
| `MODE` | Show the mode list (display only; `Esc` returns) |
| `q` | Quit |

`2ND`, `ALPHA`, `MATH`, `APPS`, `PRGM`, `VARS`, `STAT`, `X` and the arrow keys are drawn but do nothing yet.

**Keyboard**: digits, `+ - * /`, `Enter` (evaluate), `Backspace` (delete), and `s`/`c`/`t`/`l`/`n` for `sin(`/`cos(`/`tan(`/`log(`/`ln(`. Parentheses, `.` and `^` are mouse-only for now.

**Evaluator** (`src/math_engine.c`):

- `+ - * / ^` with normal precedence; `^` evaluates left to right, as on a TI-84
- `neg` binds tighter than `*` but looser than `^` (`neg2^2` is -4)
- Implicit multiplication: `2sin(30)`, `2(3+4)`, `(1+1)(2+2)`
- Trig is in degrees; missing closing parentheses at the end are filled in (`tan(45` works)
- Malformed input shows `nan` instead of a result; dividing by zero gives 0 and logs an error
- Every evaluation logs its steps to stdout

`src/config.c` has command-line options (`--help`, `--ui`, `--sound`, …), but `main` does not call it yet, so `./TI84` takes no options.

## License

GPL-3.0. See [LICENSE](LICENSE).
