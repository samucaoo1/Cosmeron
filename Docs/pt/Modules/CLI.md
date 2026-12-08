# CLI

O módulo **CLI** oferece consulta direta de argumentos de linha de comando, validação e parsing declarativo de esquemas de comandos/subcomandos/opções/posicionais e geração de texto de ajuda formatado em C11 sem dependências sobre a Cosmic DSL em todos os alvos nativos e WebAssembly (`WASI` / `Emscripten`).

## Cabeçalhos

~~~c
#include "Cosmeron/Modules/CLI/CLI.h"
~~~

O cabeçalho guarda-chuva inclui todos os 3 subcomponentes:

- `Modules/CLI/Arguments/Arguments.h`
- `Modules/CLI/Command/Command.h`
- `Modules/CLI/Help/Help.h`

---

# Visão Geral

| Subcomponente | Entidades DSL | Responsabilidade |
| --- | --- | --- |
| `Common` | `ENUM_EX(Limit)`, `ENUM_EX(OptionKind)`, `ENUM_EX(DiagnosticCode)`, `STRUCT(Arguments)`, `STRUCT(Option)`, `STRUCT(Positional)`, `STRUCT(Command)`, `STRUCT(Match)`, `STRUCT(Diagnostic)` | Descritores de esquema, registros de correspondência e diagnósticos estruturados de CLI. |
| `Arguments` | `PACKAGE(Arguments)` | Consultas diretas em `argc`/`argv` (`Create`, `Count`, `Has`, `StringAt`, `String`, `ViewAt`, `View`, `I64`, `U64`, `F64`) parando em `--`. |
| `Command` | `PACKAGE(Command)` | `Parse` declarativo com opções curtas/longas, `--opt=val`, agrupamento de flags, subcomandos, regras required/repeatable/exclusive, posicionais variádicos e sondagem de capacidade. |
| `Help` | `PACKAGE(Help)` | `Help_Write` gera texto de uso formatado para comandos, opções, posicionais e subcomandos. |

A emissão de `FunctionTable` pode ser desativada globalmente via `CLI_DISABLE_FUNCTION_TABLE` ou por alvo via `CLI_<TARGET>_DISABLE_FUNCTION_TABLE`.

---

# Referência Rápida

~~~c
MODULE_TYPE(CLI, Arguments) args = MODULE_CALL(CLI, Arguments, Create, (argc, argv));
uint64_t port = 0U;
if (MODULE_CALL(CLI, Arguments, U64, (&args, "--port", &port)) == STATUS_CONST(SUCCESS)) {
  /* usar port */
}
~~~
