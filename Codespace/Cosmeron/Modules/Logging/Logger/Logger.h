#pragma once

#include "../Sink/Sink.h"

/* ========================================================================== */
/* Object & Package Declaration: Logging_TLogger & Logging_Registry           */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Logging,
    OBJECT(Logger,
        FIELDS(
            const char *name;
            MODULE_ENUM(Logging, Level) level;
            MODULE_TYPE(Logging, Sink)
                *sinks[MODULE_CONST(Logging, Limit, MAX_SINKS)];
            size_t sinkCount;
            TDELEGATE(LoggingFilter) filter;
            uint64_t loggedCount;
            uint64_t droppedCount;
        ),
        EVENT_PROCEDURE(Logged,
                        ((const MODULE_TYPE(Logging, Record) *, record))),
        OPERATION(Configure,
                  (const char *name, MODULE_ENUM(Logging, Level) level)),
        PROCEDURE(Destroy, ()),
        OPERATION(AddSink, (MODULE_TYPE(Logging, Sink) *sink)),
        OPERATION(RemoveSink, (const MODULE_TYPE(Logging, Sink) *sink)),
        PROCEDURE(ClearSinks, ()),
        OPERATION(SetLevel, (MODULE_ENUM(Logging, Level) level)),
        PROCEDURE(SetFilter, (TDELEGATE(LoggingFilter) filter)),
        PROCEDURE(ClearFilter, ()),
        OPERATION(Flush, ()),
        OPERATION(LogRecord, (const MODULE_TYPE(Logging, Record) *record)),
        OPERATION(Log,
                  (MODULE_ENUM(Logging, Level) level, const char *message,
                   const char *file, uint32_t line, const char *function)),
        OPERATION(LogWithTag,
                  (MODULE_ENUM(Logging, Level) level, const char *tag,
                   const char *message, const char *file, uint32_t line,
                   const char *function)),
        OPERATION(LogWithContext,
                  (MODULE_ENUM(Logging, Level) level, const char *message,
                   const MODULE_TYPE(Diagnostic, Context) *context)),
        OPERATION(LogError,
                  (MODULE_ENUM(Logging, Level) level,
                   const MODULE_TYPE(Condition, Error) *error)),
        OPERATION(LogStacktrace,
                  (MODULE_ENUM(Logging, Level) level, const char *message,
                   const MODULE_TYPE(Diagnostic, Stacktrace) *stacktrace,
                   const char *file, uint32_t line, const char *function)),
        OPERATION(LogFormat,
                  (MODULE_ENUM(Logging, Level) level, const char *file,
                   uint32_t line, const char *function, const char *format,
                   ...)),
        OPERATION_INLINE(Trace, (const char *message), {
          return MODULE_FUNC(Logging, Logger, Log)(
              self, MODULE_CONST(Logging, Level, TRACE), message, NULL, 0U,
              NULL);
        }),
        OPERATION_INLINE(Debug, (const char *message), {
          return MODULE_FUNC(Logging, Logger, Log)(
              self, MODULE_CONST(Logging, Level, DEBUG), message, NULL, 0U,
              NULL);
        }),
        OPERATION_INLINE(Info, (const char *message), {
          return MODULE_FUNC(Logging, Logger, Log)(
              self, MODULE_CONST(Logging, Level, INFO), message, NULL, 0U,
              NULL);
        }),
        OPERATION_INLINE(Warn, (const char *message), {
          return MODULE_FUNC(Logging, Logger, Log)(
              self, MODULE_CONST(Logging, Level, WARN), message, NULL, 0U,
              NULL);
        }),
        OPERATION_INLINE(Error, (const char *message), {
          return MODULE_FUNC(Logging, Logger, Log)(
              self, MODULE_CONST(Logging, Level, ERROR), message, NULL, 0U,
              NULL);
        }),
        OPERATION_INLINE(Fatal, (const char *message), {
          return MODULE_FUNC(Logging, Logger, Log)(
              self, MODULE_CONST(Logging, Level, FATAL), message, NULL, 0U,
              NULL);
        }),
        CONST_FUNCTION_INLINE(const char *, Name, (), {
          return self != NULL && self->name != NULL ? self->name : "";
        }),
        CONST_FUNCTION_INLINE(MODULE_ENUM(Logging, Level), Level, (), {
          return self != NULL ? self->level
                              : MODULE_CONST(Logging, Level, OFF);
        }),
        CONST_FUNCTION_INLINE(size_t, SinkCount, (), {
          return self != NULL ? self->sinkCount : 0U;
        }),
        CONST_FUNCTION_INLINE(uint64_t, LoggedCount, (), {
          return self != NULL ? self->loggedCount : 0ULL;
        }),
        CONST_FUNCTION_INLINE(uint64_t, DroppedCount, (), {
          return self != NULL ? self->droppedCount : 0ULL;
        }),
        CONST_PREDICATE_INLINE(IsEnabled,
                               (MODULE_ENUM(Logging, Level) level), {
          return self != NULL &&
                 MODULE_IFUNC(Logging, IsValidLevel)(level) &&
                 self->level != MODULE_CONST(Logging, Level, OFF) &&
                 level >= self->level;
        })
    ),

    PACKAGE(Registry,
        FUNCTION(MODULE_TYPE(Logging, Logger) *, GetDefault, ()),
        PROCEDURE(SetDefault, (MODULE_TYPE(Logging, Logger) *logger))
    )
));

#include "Impl/Logger.impl"

/* EOF */
