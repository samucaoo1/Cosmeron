# Parsing

El módulo **Parsing** proporciona análisis, lectura en streaming (pull readers), mutación y serialización de formatos de datos en C11 sin dependencias sobre la Cosmic DSL, con validación estricta de UTF-8, manejo de BOM, parsing numérico independiente de locale, límites configurables de profundidad/nodos/bytes y diagnósticos con offset/línea/columna en todos los destinos nativos y WebAssembly (`WASI` / `Emscripten`).

## Encabezados

~~~c
#include "Cosmeron/Modules/Parsing/Parsing.h"
~~~

El encabezado paraguas incluye los 7 subcomponentes:

- `Modules/Parsing/Slice/Slice.h`
- `Modules/Parsing/CSV/CSV.h`
- `Modules/Parsing/INI/INI.h`
- `Modules/Parsing/JSON/JSON.h`
- `Modules/Parsing/TOML/TOML.h`
- `Modules/Parsing/XML/XML.h`
- `Modules/Parsing/YAML/YAML.h`

---

# Resumen

| Subcomponente | Entidades DSL | Responsabilidad |
| --- | --- | --- |
| `Common` | `ENUM_EX(Limit)`, `ENUM_EX(DiagnosticCode)`, `STRUCT(Diagnostic)`, `STRUCT(Limits)` | Límites compartidos (`DEFAULT_DEPTH`, `DEFAULT_NODES`, `DEFAULT_BYTES`), cursor UTF-8/BOM y diagnósticos de línea/columna. |
| `Slice` | `PACKAGE(Slice)` | `Create`, `Equal`, `U64`, `I64`, `F64` (independiente de locale) y `Bool` sobre `Text_View8`. |
| `CSV` | `STRUCT(CSVField)`, `STRUCT(CSVReader)`, `STRUCT(CSVRecord)`, `STRUCT(CSVDocument)`, `PACKAGE(CSV)` | Pull reader (`ReaderCreate`, `Next`, `FieldWrite`) y DOM (`Parse`, `Field`, `Set`, `Write`, `Free`). |
| `INI` | `STRUCT(INIEntry)`, `STRUCT(INIReader)`, `STRUCT(INIDocument)`, `PACKAGE(INI)` | Lector en streaming (`ReaderCreate`, `Next`) y DOM con secciones (`Parse`, `Get`, `Set`, `Remove`, `Write`, `Free`). |
| `JSON` | `ENUM_EX(JSONKind)`, `ENUM_EX(JSONTokenKind)`, `STRUCT(JSONValue)`, `STRUCT(JSONDocument)`, `STRUCT(JSONToken)`, `STRUCT(JSONReader)`, `PACKAGE(JSON)` | Parser/writer RFC 8259 (`Parse`, `ParseWithLimits`, `Get`, `At`, `Set`, `Append`, `Remove`, `Write`, `Free`) y pull reader (`ReaderCreate`, `Next`, `TokenWrite`). |
| `TOML` | `ENUM_EX(TOMLKind)`, `STRUCT(TOMLValue)`, `STRUCT(TOMLDocument)`, `PACKAGE(TOML)` | Tablas, arreglos y escalares TOML (`Parse`, `Get`, `At`, `String`, `I64`, `F64`, `Bool`, `Set`, `Remove`, `Write`, `Free`). |
| `XML` | `ENUM_EX(XMLKind)`, `STRUCT(XMLEvent)`, `STRUCT(XMLReader)`, `STRUCT(XMLDocument)`, `PACKAGE(XML)` | Flujo de eventos pull (`ReaderCreate`, `Next`, `TextWrite`) y DOM (`Parse`, `Attribute`, `SetAttribute`, `Write`, `Free`). |
| `YAML` | `ENUM_EX(YAMLKind)`, `STRUCT(YAMLValue)`, `STRUCT(YAMLDocument)`, `PACKAGE(YAML)` | Parser YAML block/flow (`Parse`, `Get`, `GetMutable`, `At`, `AtMutable`, `Scalar`, `SetScalar`, `Write`, `Free`). |

La emisión de `FunctionTable` se puede desactivar globalmente con `PARSING_DISABLE_FUNCTION_TABLE` o por destino con `PARSING_<TARGET>_DISABLE_FUNCTION_TABLE`.

---

# Referencia Rápida

~~~c
MODULE_TYPE(Parsing, JSONDocument) doc = {0};
MODULE_TYPE(Parsing, Diagnostic) diag = {0};
const char *src = "{\"name\":\"Cosmeron\",\"version\":5}";

MODULE_CALL(Parsing, JSON, Parse, (src, strlen(src), &doc, &diag));
MODULE_CALL(Parsing, JSON, Free, (&doc));
~~~
