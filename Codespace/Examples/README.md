# Cosmeron Examples

Usage examples for the refactored C11 DSL modules in `Codespace/Cosmeron/`.

## Structure

- `Core/`
  - `Algorithm.c` — `Comparison`, `Swap`, `Repeat`
  - `Bit.c` — `Bit` (32/64-bit) and `Bitset128`
  - `Condition.c` — `OPSTATUS`, `Error`, `DEFER`
  - `Diagnostic.c` — `Context` and `Format`
  - `Memory.c` — `Arena`, `Pool`, `Stream`
  - `Module.c` — `MODULE`, `OBJECT`, `EVENT_PROCEDURE`, `OBJECT_MUTATE`
  - `Preprocessor.c` — `Detect.h` normalized platform/compiler/architecture flags
  - `Types.c` — `Optional`, `Result`, `ByteTag32`
- `Modules/`
  - `Christmas.c` — Fullscreen terminal Christmas animation with twinkling lights, interactive snow (mouse click & keyboard), and debug HUD
  - `Container.c` — `Array_Vector`, `Hash_Map`, `Iterator`
  - `Input.c` — `Context`, `ActionMap`, `LastPressed`, `KeyPressed` event
  - `Math.c` — `Clamp`, `Arithmetic` (checked & saturating), `Equation`
  - `Numeric.c` — `Rational`, `Complex`, `Fixed`, `Bigint128`
  - `Text.c` — `Builder`, `String8`, `View8`, `Format`
  - `Tuple.c` — `Pair`, `Triple`, `Quad`
  - `Universe.c` — Solar System & Universe N-body simulator (TUI half-blocks + native GUI window) with interactive TUI startup launcher, showcasing `Memory`, `Math`, `Random`, `Chrono`, `Text`, `CLI`, `File`, `Input`, `UI`, and `Graphics`

## Building & Running

Compile any example with strict C11 flags:

```sh
cc -std=c11 -Wall -Wextra -Wpedantic -Werror -D_POSIX_C_SOURCE=200809L \
  Codespace/Examples/Modules/Text.c -o /tmp/example-text && /tmp/example-text
```
