# Logging

El módulo **Logging** proporciona registro de logs estructurado y en texto en C11 sin dependencias sobre Cosmic DSL, con marcas de tiempo ISO-8601 `Chrono_TInstant`, campos estructurados `Field` sin asignación en heap, formato JSON con escape completo, enrutamiento multi-sink (`CONSOLE`, `CFILE`, `STREAM`, `ROTATING_FILE`, `BUFFER` y sinks personalizados mediante `TDELEGATE(LoggingSinkWriter)`), filtros `TDELEGATE(LoggingFilter)`, integración directa con `Core/Diagnostic` y `Core/Condition/Error`, eventos reactivos `Logged` y registro de logger predeterminado en todas las plataformas nativas y WebAssembly (`WASI` / `Emscripten`).

## Cabeceras

~~~c
#include "Cosmeron/Modules/Logging/Logging.h"
~~~

La cabecera paraguas incluye los 4 subcomponentes:

- `Modules/Logging/Record/Record.h`
- `Modules/Logging/Format/Format.h`
- `Modules/Logging/Sink/Sink.h`
- `Modules/Logging/Logger/Logger.h`

---

# Resumen

| Subcomponente | Entidades DSL | Responsabilidad |
| --- | --- | --- |
| `Record` | `ENUM_EX(Level)`, `ENUM_EX(FieldKind)`, `STRUCT(Field)`, `STRUCT(Record)`, `PACKAGE(Field)`, `PACKAGE(Level)`, `PACKAGE(Record)` | Niveles (`TRACE`..`OFF`), campos tipados (`String`, `Int64`, `UInt64`, `Double`, `Bool`), `Record_Create`, `Record_FromContext` (`Diagnostic_TContext`) y `Record_AddField`. |
| `Format` | `ENUM_EX(FormatKind)`, `ENUM_EX(FormatFlag)`, `PACKAGE(Format)` | `Format_Text` (`COLORS`, `TIMESTAMP` ISO-8601 UTC, `SOURCE`, `FUNCTION`, `FIELDS`) y `Format_JSON` (escape JSON completo + objeto `"fields"`). Devuelve `INSUFFICIENT_SPACE` al truncar. |
| `Sink` | `ENUM_EX(SinkKind)`, `DELEGATE_OPERATION(LoggingSinkWriter)`, `DELEGATE_PREDICATE(LoggingFilter)`, `OBJECT(Sink)` | `ConfigureConsole`, `ConfigureCFile`, `ConfigureStream`, `ConfigureRotatingFile` (rotación por tamaño con respaldos), `ConfigureBuffer`, `ConfigureCustom`, `SetFormatFlags`, `SetFilter`, `Write`, `Flush`, `Close`. |
| `Logger` | `OBJECT(Logger)`, `PACKAGE(Registry)` | `Configure`, `Destroy`, `AddSink`, `RemoveSink`, `ClearSinks`, `SetLevel`, `SetFilter`, `Log`, `LogWithTag`, `LogWithContext`, `LogError` (cadena `Condition_TError`), `LogStacktrace` (`Diagnostic_TStacktrace`), `LogFormat`, `Trace`..`Fatal`, `LoggedCount`, `DroppedCount`, `EVENT_PROCEDURE(Logged)` y `Registry_GetDefault`/`SetDefault`. |

La emisión de `FunctionTable` puede desactivarse globalmente mediante `LOGGING_DISABLE_FUNCTION_TABLE` o por objetivo mediante `LOGGING_<TARGET>_DISABLE_FUNCTION_TABLE`.

---

# Referencia Rápida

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
