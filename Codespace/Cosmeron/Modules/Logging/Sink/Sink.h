#pragma once

#include "../Format/Format.h"

/* ========================================================================== */
/* Delegates & Object Declaration: Logging_TSink                              */
/* ========================================================================== */

COSMERON_PROTECTED(DELEGATE_OPERATION(
    LoggingSinkWriter, (const MODULE_TYPE(Logging, Record) *record)));

COSMERON_PROTECTED(DELEGATE_PREDICATE(
    LoggingFilter, (const MODULE_TYPE(Logging, Record) *record)));

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Logging,
    OBJECT(Sink,
        FIELDS(
            MODULE_ENUM(Logging, SinkKind) kind;
            MODULE_ENUM(Logging, Level) minLevel;
            MODULE_ENUM(Logging, FormatKind) formatKind;
            uint32_t formatFlags;
            FILE *cfile;
            MODULE_TYPE(File, Stream) *stream;
            MODULE_TYPE(File, Stream) rotatingStream;
            char rotatingPath[MODULE_CONST(Logging, Limit, MAX_PATH_BUFFER)];
            uint64_t maxBytes;
            uint64_t currentBytes;
            uint32_t maxBackups;
            char *buffer;
            size_t bufferCapacity;
            size_t bufferWritten;
            TDELEGATE(LoggingSinkWriter) customWriter;
            TDELEGATE(LoggingFilter) filter;
        ),
        OPERATION(ConfigureConsole,
                  (MODULE_ENUM(Logging, Level) minLevel, bool useColors,
                   MODULE_ENUM(Logging, FormatKind) formatKind)),
        OPERATION(ConfigureCFile,
                  (MODULE_ENUM(Logging, Level) minLevel, FILE *file,
                   MODULE_ENUM(Logging, FormatKind) formatKind)),
        OPERATION(ConfigureStream,
                  (MODULE_ENUM(Logging, Level) minLevel,
                   MODULE_TYPE(File, Stream) *stream,
                   MODULE_ENUM(Logging, FormatKind) formatKind)),
        OPERATION(ConfigureRotatingFile,
                  (MODULE_ENUM(Logging, Level) minLevel, const char *path,
                   uint64_t maxBytes, uint32_t maxBackups,
                   MODULE_ENUM(Logging, FormatKind) formatKind)),
        OPERATION(ConfigureBuffer,
                  (MODULE_ENUM(Logging, Level) minLevel, char *buffer,
                   size_t capacity,
                   MODULE_ENUM(Logging, FormatKind) formatKind)),
        OPERATION(ConfigureCustom,
                  (MODULE_ENUM(Logging, Level) minLevel,
                   TDELEGATE(LoggingSinkWriter) writer)),
        OPERATION(Close, ()),
        OPERATION(SetMinLevel, (MODULE_ENUM(Logging, Level) minLevel)),
        OPERATION(SetFormat, (MODULE_ENUM(Logging, FormatKind) formatKind)),
        PROCEDURE(SetFormatFlags, (uint32_t flags)),
        PROCEDURE(SetColors, (bool useColors)),
        PROCEDURE(SetFilter, (TDELEGATE(LoggingFilter) filter)),
        PROCEDURE(ClearFilter, ()),
        OPERATION(Write, (const MODULE_TYPE(Logging, Record) *record)),
        OPERATION(Flush, ()),
        PROCEDURE(ResetBuffer, ()),
        CONST_FUNCTION_INLINE(MODULE_ENUM(Logging, SinkKind), Kind, (), {
          return self != NULL ? self->kind
                              : MODULE_CONST(Logging, SinkKind, CONSOLE);
        }),
        CONST_FUNCTION_INLINE(MODULE_ENUM(Logging, Level), MinLevel, (), {
          return self != NULL ? self->minLevel
                              : MODULE_CONST(Logging, Level, OFF);
        }),
        CONST_FUNCTION_INLINE(uint32_t, FormatFlags, (), {
          return self != NULL ? self->formatFlags : 0U;
        }),
        CONST_FUNCTION_INLINE(size_t, Written, (), {
          return self != NULL ? self->bufferWritten : 0U;
        })
    )
));

#include "Impl/Sink.impl"

/* EOF */
