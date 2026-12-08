# Logging

O módulo **Logging** fornece registro de logs estruturado e em texto em C11 sem dependências sobre a Cosmic DSL, com timestamps ISO-8601 `Chrono_TInstant`, campos estruturados `Field` sem alocação em heap, formatação JSON com escape completo, roteamento multi-sink (`CONSOLE`, `CFILE`, `STREAM`, `ROTATING_FILE`, `BUFFER` e sinks customizados via `TDELEGATE(LoggingSinkWriter)`), filtros `TDELEGATE(LoggingFilter)`, integração direta com `Core/Diagnostic` e `Core/Condition/Error`, eventos reativos `Logged` e registro de logger padrão para todas as plataformas nativas e WebAssembly (`WASI` / `Emscripten`).

## Cabeçalhos

~~~c
#include "Cosmeron/Modules/Logging/Logging.h"
~~~

O cabeçalho guarda-chuva inclui os 4 subcomponentes:

- `Modules/Logging/Record/Record.h`
- `Modules/Logging/Format/Format.h`
- `Modules/Logging/Sink/Sink.h`
- `Modules/Logging/Logger/Logger.h`

---

# Visão Geral

| Subcomponente | Entidades DSL | Responsabilidade |
| --- | --- | --- |
| `Record` | `ENUM_EX(Level)`, `ENUM_EX(FieldKind)`, `STRUCT(Field)`, `STRUCT(Record)`, `PACKAGE(Field)`, `PACKAGE(Level)`, `PACKAGE(Record)` | Níveis (`TRACE`..`OFF`), campos tipados (`String`, `Int64`, `UInt64`, `Double`, `Bool`), `Record_Create`, `Record_FromContext` (`Diagnostic_TContext`) e `Record_AddField`. |
| `Format` | `ENUM_EX(FormatKind)`, `ENUM_EX(FormatFlag)`, `PACKAGE(Format)` | `Format_Text` (`COLORS`, `TIMESTAMP` ISO-8601 UTC, `SOURCE`, `FUNCTION`, `FIELDS`) e `Format_JSON` (escape JSON completo + objeto `"fields"`). Retorna `INSUFFICIENT_SPACE` em truncamento. |
| `Sink` | `ENUM_EX(SinkKind)`, `DELEGATE_OPERATION(LoggingSinkWriter)`, `DELEGATE_PREDICATE(LoggingFilter)`, `OBJECT(Sink)` | `ConfigureConsole`, `ConfigureCFile`, `ConfigureStream`, `ConfigureRotatingFile` (rotação por tamanho com backups), `ConfigureBuffer`, `ConfigureCustom`, `SetFormatFlags`, `SetFilter`, `Write`, `Flush`, `Close`. |
| `Logger` | `OBJECT(Logger)`, `PACKAGE(Registry)` | `Configure`, `Destroy`, `AddSink`, `RemoveSink`, `ClearSinks`, `SetLevel`, `SetFilter`, `Log`, `LogWithTag`, `LogWithContext`, `LogError` (cadeia `Condition_TError`), `LogStacktrace` (`Diagnostic_TStacktrace`), `LogFormat`, `Trace`..`Fatal`, `LoggedCount`, `DroppedCount`, `EVENT_PROCEDURE(Logged)` e `Registry_GetDefault`/`SetDefault`. |

A emissão de `FunctionTable` pode ser desativada globalmente via `LOGGING_DISABLE_FUNCTION_TABLE` ou por alvo via `LOGGING_<TARGET>_DISABLE_FUNCTION_TABLE`.

---

# Referência Rápida

~~~c
MODULE_TYPE(Logging, Sink) sink;
MODULE_CALL(Logging, Sink, ConfigureRotatingFile,
            (&sink, MODULE_CONST(Logging, Level, INFO), "app.log",
             1024U * 1024U, 3U, MODULE_CONST(Logging, FormatKind, JSON)));

MODULE_TYPE(Logging, Logger) logger;
MODULE_CALL(Logging, Logger, Configure,
            (&logger, "App", MODULE_CONST(Logging, Level, INFO)));
MODULE_CALL(Logging, Logger, AddSink, (&logger, &sink));
MODULE_CALL(Logging, Logger, Info, (&logger, "Service started"));
~~~
