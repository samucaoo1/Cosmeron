#pragma once

#include "../Impl/Common.inc"

/* ========================================================================== */
/* TracePhase X-Macro Table (Row-Tuple Pattern)                               */
/* ========================================================================== */

#define PROFILE_TRACE_PHASE_COL_NAME(NAME, VALUE) NAME
#define PROFILE_TRACE_PHASE_COL_VALUE(NAME, VALUE) VALUE
#define PROFILE_TRACE_PHASE_GET(FIELD, ROW)                                    \
  PP_OP_CAT2(PROFILE_TRACE_PHASE_COL_, FIELD) ROW

#define PROFILE_TRACE_PHASE_TABLE(X)                                           \
  X((BEGIN, 'B'))                                                              \
  X((END, 'E'))                                                                \
  X((COMPLETE, 'X'))                                                           \
  X((INSTANT, 'i'))                                                            \
  X((COUNTER, 'C'))

/* ========================================================================== */
/* Declarative Types & Objects: TraceEvent, Tracer, ZoneScope                 */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Profile,
    ENUM_EX(TracePhase, PROFILE_TRACE_PHASE_TABLE, QUALIFIED),

    STRUCT(TraceEvent,
        FIELDS(
            const char *name;
            const char *category;
            MODULE_ENUM(Profile, TracePhase) phase;
            uint64_t timestampNs;
            uint64_t durationNs;
            uint64_t threadId;
            double counterValue;
        )
    ),

    OBJECT(Tracer,
        FIELDS(
            MODULE_TYPE(Profile, TraceEvent) *events;
            size_t count;
            size_t capacity;
            uint64_t baseNs;
            MODULE_ITYPE(Profile, Lock) lock;
        ),
        OPERATION(Create, (size_t capacity)),
        PROCEDURE(Destroy, ()),
        PROCEDURE(Reset, ()),
        OPERATION(BeginZone, (const char *name, const char *category)),
        OPERATION(EndZone, (const char *name, const char *category)),
        OPERATION(RecordComplete,
                  (const char *name, const char *category, uint64_t startNs,
                   uint64_t durationNs)),
        OPERATION(Instant, (const char *name, const char *category)),
        OPERATION(RecordCounter, (const char *name, double value)),
        CONST_FUNCTION_INLINE(size_t, EventCount, (), {
          return self != NULL ? self->count : 0U;
        }),
        CONST_OPERATION(ExportChromeJson,
                        (char *dst, size_t capacity, size_t *outWritten)),
        CONST_OPERATION(ExportChromeJsonToStream,
                        (MODULE_TYPE(Memory, Stream) *stream))
    ),

    OBJECT(ZoneScope,
        FIELDS(
            MODULE_TYPE(Profile, Tracer) *tracer;
            const char *name;
            const char *category;
            uint64_t startNs;
            bool active;
        ),
        OPERATION(Begin,
                  (MODULE_TYPE(Profile, Tracer) *tracer, const char *name,
                   const char *category)),
        PROCEDURE(End, ()),
        OPERATION(BindDefer, (MODULE_TYPE(Condition, Defer) *defer))
    )
));

/* Pure C11 scoped zone guard macro (no compiler extensions). */
#define PROFILE_ZONE(tracerPtr, nameStr, catStr)                               \
  for (MODULE_TYPE(Profile, ZoneScope) PP_OP_CAT2(prof_zone_, __LINE__) =      \
           {0};                                                                \
       PP_OP_CAT2(prof_zone_, __LINE__).tracer == NULL &&                      \
       (MODULE_FUNC(Profile, ZoneScope, Begin)(                                \
            &PP_OP_CAT2(prof_zone_, __LINE__), (tracerPtr), (nameStr),         \
            (catStr)) == STATUS_CONST(SUCCESS));                               \
       MODULE_FUNC(Profile, ZoneScope, End)(&PP_OP_CAT2(prof_zone_, __LINE__)))

#include "Impl/Trace.impl"

/* EOF */
