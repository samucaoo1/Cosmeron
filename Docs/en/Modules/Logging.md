# Logging

The **Logging** module provides zero-dependency C11 structured and text logging built on the Cosmic DSL, featuring `Chrono_TInstant` ISO-8601 timestamps, zero-heap structured `Field`s, JSON-escaped formatting, multi-sink routing (`CONSOLE`, `CFILE`, `STREAM`, `ROTATING_FILE`, `BUFFER`, and `TDELEGATE(LoggingSinkWriter)` custom sinks), `DELEGATE_PREDICATE(LoggingFilter)` filtering, direct `Core/Diagnostic` & `Core/Condition/Error` integration, reactive `Logged` events, and a default logger registry across all native and WebAssembly (`WASI` / `Emscripten`) targets.

## Headers

~~~c
#include "Cosmeron/Modules/Logging/Logging.h"
~~~

The umbrella header includes all 4 subcomponents:

- `Modules/Logging/Record/Record.h`
- `Modules/Logging/Format/Format.h`
- `Modules/Logging/Sink/Sink.h`
- `Modules/Logging/Logger/Logger.h`

---

# Overview

| Subcomponent | DSL Entities | Responsibility |
| --- | --- | --- |
| `Record` | `ENUM_EX(Level)`, `ENUM_EX(FieldKind)`, `STRUCT(Field)`, `STRUCT(Record)`, `PACKAGE(Field)`, `PACKAGE(Level)`, `PACKAGE(Record)` | Log levels (`TRACE`..`OFF`), typed structured fields (`String`, `Int64`, `UInt64`, `Double`, `Bool`), `Record_Create`, `Record_FromContext` (`Diagnostic_TContext`), and `Record_AddField`. |
| `Format` | `ENUM_EX(FormatKind)`, `ENUM_EX(FormatFlag)`, `PACKAGE(Format)` | `Format_Text` (configurable `COLORS`, `TIMESTAMP` ISO-8601 UTC, `SOURCE`, `FUNCTION`, `FIELDS`) and `Format_JSON` (full RFC 8259 string escaping + `"fields"` object). Returns `INSUFFICIENT_SPACE` on truncation. |
| `Sink` | `ENUM_EX(SinkKind)`, `DELEGATE_OPERATION(LoggingSinkWriter)`, `DELEGATE_PREDICATE(LoggingFilter)`, `OBJECT(Sink)` | `ConfigureConsole`, `ConfigureCFile`, `ConfigureStream`, `ConfigureRotatingFile` (size-based rotation with backups), `ConfigureBuffer`, `ConfigureCustom`, `SetFormatFlags`, `SetFilter`, `Write`, `Flush`, `Close`. |
| `Logger` | `OBJECT(Logger)`, `PACKAGE(Registry)` | `Configure`, `Destroy`, `AddSink`, `RemoveSink`, `ClearSinks`, `SetLevel`, `SetFilter`, `Log`, `LogWithTag`, `LogWithContext`, `LogError` (`Condition_TError` chain), `LogStacktrace` (`Diagnostic_TStacktrace`), `LogFormat`, `Trace`..`Fatal`, `LoggedCount`, `DroppedCount`, `EVENT_PROCEDURE(Logged)`, and `Registry_GetDefault`/`SetDefault`. |

`FunctionTable` emission can be disabled globally via `LOGGING_DISABLE_FUNCTION_TABLE` or per target via `LOGGING_<TARGET>_DISABLE_FUNCTION_TABLE`.

---

# Quick Reference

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
