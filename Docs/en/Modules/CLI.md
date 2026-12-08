# CLI

The **CLI** module provides zero-dependency C11 command-line argument querying, declarative command/subcommand/option/positional schema validation and parsing, and formatted help text generation built on the Cosmic DSL across all native and WebAssembly (`WASI` / `Emscripten`) targets.

## Headers

~~~c
#include "Cosmeron/Modules/CLI/CLI.h"
~~~

The umbrella header includes all 3 subcomponents:

- `Modules/CLI/Arguments/Arguments.h`
- `Modules/CLI/Command/Command.h`
- `Modules/CLI/Help/Help.h`

---

# Overview

| Subcomponent | DSL Entities | Responsibility |
| --- | --- | --- |
| `Common` | `ENUM_EX(Limit)`, `ENUM_EX(OptionKind)`, `ENUM_EX(DiagnosticCode)`, `STRUCT(Arguments)`, `STRUCT(Option)`, `STRUCT(Positional)`, `STRUCT(Command)`, `STRUCT(Match)`, `STRUCT(Diagnostic)` | Schema descriptors, match records, and structured CLI diagnostics. |
| `Arguments` | `PACKAGE(Arguments)` | Direct `argc`/`argv` queries (`Create`, `Count`, `Has`, `StringAt`, `String`, `ViewAt`, `View`, `I64`, `U64`, `F64`) stopping at `--`. |
| `Command` | `PACKAGE(Command)` | Declarative `Parse` with short/long options, `--opt=val`, flag bundling, subcommands, required/repeatable/exclusive rules, variadic positionals, and capacity probing. |
| `Help` | `PACKAGE(Help)` | `Help_Write` renders formatted command, option, positional, and subcommand usage text. |

`FunctionTable` emission can be disabled globally via `CLI_DISABLE_FUNCTION_TABLE` or per target via `CLI_<TARGET>_DISABLE_FUNCTION_TABLE`.

---

# Quick Reference

~~~c
MODULE_TYPE(CLI, Arguments) args = MODULE_CALL(CLI, Arguments, Create, (argc, argv));
uint64_t port = 0U;
if (MODULE_CALL(CLI, Arguments, U64, (&args, "--port", &port)) == STATUS_CONST(SUCCESS)) {
  /* use port */
}
~~~
