# CLI

El módulo **CLI** proporciona consulta directa de argumentos de línea de comandos, validación y parsing declarativo de esquemas de comandos/subcomandos/opciones/posicionales y generación de texto de ayuda formateado en C11 sin dependencias sobre la Cosmic DSL en todos los destinos nativos y WebAssembly (`WASI` / `Emscripten`).

## Encabezados

~~~c
#include "Cosmeron/Modules/CLI/CLI.h"
~~~

El encabezado paraguas incluye los 3 subcomponentes:

- `Modules/CLI/Arguments/Arguments.h`
- `Modules/CLI/Command/Command.h`
- `Modules/CLI/Help/Help.h`

---

# Resumen

| Subcomponente | Entidades DSL | Responsabilidad |
| --- | --- | --- |
| `Common` | `ENUM_EX(Limit)`, `ENUM_EX(OptionKind)`, `ENUM_EX(DiagnosticCode)`, `STRUCT(Arguments)`, `STRUCT(Option)`, `STRUCT(Positional)`, `STRUCT(Command)`, `STRUCT(Match)`, `STRUCT(Diagnostic)` | Descriptores de esquema, registros de coincidencia y diagnósticos estructurados de CLI. |
| `Arguments` | `PACKAGE(Arguments)` | Consultas directas sobre `argc`/`argv` (`Create`, `Count`, `Has`, `StringAt`, `String`, `ViewAt`, `View`, `I64`, `U64`, `F64`) deteniéndose en `--`. |
| `Command` | `PACKAGE(Command)` | `Parse` declarativo con opciones cortas/largas, `--opt=val`, agrupación de flags, subcomandos, reglas required/repeatable/exclusive, posicionales variádicos y sondeo de capacidad. |
| `Help` | `PACKAGE(Help)` | `Help_Write` genera texto de uso formateado para comandos, opciones, posicionales y subcomandos. |

La emisión de `FunctionTable` se puede desactivar globalmente con `CLI_DISABLE_FUNCTION_TABLE` o por destino con `CLI_<TARGET>_DISABLE_FUNCTION_TABLE`.

---

# Referencia Rápida

~~~c
MODULE_TYPE(CLI, Arguments) args = MODULE_CALL(CLI, Arguments, Create, (argc, argv));
uint64_t port = 0U;
if (MODULE_CALL(CLI, Arguments, U64, (&args, "--port", &port)) == STATUS_CONST(SUCCESS)) {
  /* usar port */
}
~~~
