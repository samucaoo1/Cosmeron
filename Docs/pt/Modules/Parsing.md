# Parsing

O módulo **Parsing** oferece análise, leitura em streaming (pull readers), mutação e serialização de formatos de dados em C11 sem dependências sobre a Cosmic DSL, com validação estrita de UTF-8, tratamento de BOM, parsing numérico independente de locale, limites configuráveis de profundidade/nós/bytes e diagnósticos com offset/linha/coluna em todos os alvos nativos e WebAssembly (`WASI` / `Emscripten`).

## Cabeçalhos

~~~c
#include "Cosmeron/Modules/Parsing/Parsing.h"
~~~

O cabeçalho guarda-chuva inclui todos os 7 subcomponentes:

- `Modules/Parsing/Slice/Slice.h`
- `Modules/Parsing/CSV/CSV.h`
- `Modules/Parsing/INI/INI.h`
- `Modules/Parsing/JSON/JSON.h`
- `Modules/Parsing/TOML/TOML.h`
- `Modules/Parsing/XML/XML.h`
- `Modules/Parsing/YAML/YAML.h`

---

# Visão Geral

| Subcomponente | Entidades DSL | Responsabilidade |
| --- | --- | --- |
| `Common` | `ENUM_EX(Limit)`, `ENUM_EX(DiagnosticCode)`, `STRUCT(Diagnostic)`, `STRUCT(Limits)` | Limites compartilhados (`DEFAULT_DEPTH`, `DEFAULT_NODES`, `DEFAULT_BYTES`), cursor UTF-8/BOM e diagnósticos de linha/coluna. |
| `Slice` | `PACKAGE(Slice)` | `Create`, `Equal`, `U64`, `I64`, `F64` (independente de locale) e `Bool` sobre `Text_View8`. |
| `CSV` | `STRUCT(CSVField)`, `STRUCT(CSVReader)`, `STRUCT(CSVRecord)`, `STRUCT(CSVDocument)`, `PACKAGE(CSV)` | Pull reader (`ReaderCreate`, `Next`, `FieldWrite`) e DOM (`Parse`, `Field`, `Set`, `Write`, `Free`). |
| `INI` | `STRUCT(INIEntry)`, `STRUCT(INIReader)`, `STRUCT(INIDocument)`, `PACKAGE(INI)` | Leitor em streaming (`ReaderCreate`, `Next`) e DOM com seções (`Parse`, `Get`, `Set`, `Remove`, `Write`, `Free`). |
| `JSON` | `ENUM_EX(JSONKind)`, `ENUM_EX(JSONTokenKind)`, `STRUCT(JSONValue)`, `STRUCT(JSONDocument)`, `STRUCT(JSONToken)`, `STRUCT(JSONReader)`, `PACKAGE(JSON)` | Parser/writer RFC 8259 (`Parse`, `ParseWithLimits`, `Get`, `At`, `Set`, `Append`, `Remove`, `Write`, `Free`) e pull reader (`ReaderCreate`, `Next`, `TokenWrite`). |
| `TOML` | `ENUM_EX(TOMLKind)`, `STRUCT(TOMLValue)`, `STRUCT(TOMLDocument)`, `PACKAGE(TOML)` | Tabelas, arrays e escalares TOML (`Parse`, `Get`, `At`, `String`, `I64`, `F64`, `Bool`, `Set`, `Remove`, `Write`, `Free`). |
| `XML` | `ENUM_EX(XMLKind)`, `STRUCT(XMLEvent)`, `STRUCT(XMLReader)`, `STRUCT(XMLDocument)`, `PACKAGE(XML)` | Stream de eventos pull (`ReaderCreate`, `Next`, `TextWrite`) e DOM (`Parse`, `Attribute`, `SetAttribute`, `Write`, `Free`). |
| `YAML` | `ENUM_EX(YAMLKind)`, `STRUCT(YAMLValue)`, `STRUCT(YAMLDocument)`, `PACKAGE(YAML)` | Parser YAML block/flow (`Parse`, `Get`, `GetMutable`, `At`, `AtMutable`, `Scalar`, `SetScalar`, `Write`, `Free`). |

A emissão de `FunctionTable` pode ser desativada globalmente via `PARSING_DISABLE_FUNCTION_TABLE` ou por alvo via `PARSING_<TARGET>_DISABLE_FUNCTION_TABLE`.

---

# Referência Rápida

~~~c
MODULE_TYPE(Parsing, JSONDocument) doc = {0};
MODULE_TYPE(Parsing, Diagnostic) diag = {0};
const char *src = "{\"name\":\"Cosmeron\",\"version\":5}";

MODULE_CALL(Parsing, JSON, Parse, (src, strlen(src), &doc, &diag));
MODULE_CALL(Parsing, JSON, Free, (&doc));
~~~
