# Parsing

The **Parsing** module provides zero-dependency C11 data format parsing, streaming pull readers, mutation, and serialization built on the Cosmic DSL, featuring strict UTF-8 validation, BOM handling, locale-independent numeric parsing, configurable depth/node/byte limits, and offset/line/column diagnostics across all native and WebAssembly (`WASI` / `Emscripten`) targets.

## Headers

~~~c
#include "Cosmeron/Modules/Parsing/Parsing.h"
~~~

The umbrella header includes all 7 subcomponents:

- `Modules/Parsing/Slice/Slice.h`
- `Modules/Parsing/CSV/CSV.h`
- `Modules/Parsing/INI/INI.h`
- `Modules/Parsing/JSON/JSON.h`
- `Modules/Parsing/TOML/TOML.h`
- `Modules/Parsing/XML/XML.h`
- `Modules/Parsing/YAML/YAML.h`

---

# Overview

| Subcomponent | DSL Entities | Responsibility |
| --- | --- | --- |
| `Common` | `ENUM_EX(Limit)`, `ENUM_EX(DiagnosticCode)`, `STRUCT(Diagnostic)`, `STRUCT(Limits)` | Shared limits (`DEFAULT_DEPTH`, `DEFAULT_NODES`, `DEFAULT_BYTES`), UTF-8/BOM cursor, and line/column diagnostics. |
| `Slice` | `PACKAGE(Slice)` | `Create`, `Equal`, `U64`, `I64`, `F64` (locale-independent), and `Bool` over `Text_View8`. |
| `CSV` | `STRUCT(CSVField)`, `STRUCT(CSVReader)`, `STRUCT(CSVRecord)`, `STRUCT(CSVDocument)`, `PACKAGE(CSV)` | Pull reader (`ReaderCreate`, `Next`, `FieldWrite`) and DOM (`Parse`, `Field`, `Set`, `Write`, `Free`). |
| `INI` | `STRUCT(INIEntry)`, `STRUCT(INIReader)`, `STRUCT(INIDocument)`, `PACKAGE(INI)` | Streaming reader (`ReaderCreate`, `Next`) and section-aware DOM (`Parse`, `Get`, `Set`, `Remove`, `Write`, `Free`). |
| `JSON` | `ENUM_EX(JSONKind)`, `ENUM_EX(JSONTokenKind)`, `STRUCT(JSONValue)`, `STRUCT(JSONDocument)`, `STRUCT(JSONToken)`, `STRUCT(JSONReader)`, `PACKAGE(JSON)` | RFC 8259 parser/writer (`Parse`, `ParseWithLimits`, `Get`, `At`, `Set`, `Append`, `Remove`, `Write`, `Free`) and pull reader (`ReaderCreate`, `Next`, `TokenWrite`). |
| `TOML` | `ENUM_EX(TOMLKind)`, `STRUCT(TOMLValue)`, `STRUCT(TOMLDocument)`, `PACKAGE(TOML)` | TOML tables/arrays/scalars (`Parse`, `Get`, `At`, `String`, `I64`, `F64`, `Bool`, `Set`, `Remove`, `Write`, `Free`). |
| `XML` | `ENUM_EX(XMLKind)`, `STRUCT(XMLEvent)`, `STRUCT(XMLReader)`, `STRUCT(XMLDocument)`, `PACKAGE(XML)` | Pull event stream (`ReaderCreate`, `Next`, `TextWrite`) and DOM (`Parse`, `Attribute`, `SetAttribute`, `Write`, `Free`). |
| `YAML` | `ENUM_EX(YAMLKind)`, `STRUCT(YAMLValue)`, `STRUCT(YAMLDocument)`, `PACKAGE(YAML)` | Block/flow YAML parser (`Parse`, `Get`, `GetMutable`, `At`, `AtMutable`, `Scalar`, `SetScalar`, `Write`, `Free`). |

`FunctionTable` emission can be disabled globally via `PARSING_DISABLE_FUNCTION_TABLE` or per target via `PARSING_<TARGET>_DISABLE_FUNCTION_TABLE`.

---

# Quick Reference

~~~c
MODULE_TYPE(Parsing, JSONDocument) doc = {0};
MODULE_TYPE(Parsing, Diagnostic) diag = {0};
const char *src = "{\"name\":\"Cosmeron\",\"version\":5}";

MODULE_CALL(Parsing, JSON, Parse, (src, strlen(src), &doc, &diag));
MODULE_CALL(Parsing, JSON, Free, (&doc));
~~~
