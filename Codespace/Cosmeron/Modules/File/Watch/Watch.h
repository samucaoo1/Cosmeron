#pragma once

#include "../Impl/Common.inc"

/* ========================================================================== */
/* WatchEventKind X-Macro Table                                               */
/* ========================================================================== */

#define FILE_WATCH_EVENT_KIND_COL_NAME(NAME, VALUE) NAME
#define FILE_WATCH_EVENT_KIND_COL_VALUE(NAME, VALUE) VALUE
#define FILE_WATCH_EVENT_KIND_GET(FIELD, ROW)                                  \
  PP_OP_CAT2(FILE_WATCH_EVENT_KIND_COL_, FIELD) ROW

#define FILE_WATCH_EVENT_KIND_TABLE(X)                                         \
  X((NONE, 0U))                                                                \
  X((CREATED, (1U << 0)))                                                      \
  X((MODIFIED, (1U << 1)))                                                     \
  X((DELETED, (1U << 2)))                                                      \
  X((RENAMED, (1U << 3)))                                                      \
  X((ALL, 0x0FU))

/* ========================================================================== */
/* Pure POD Struct & Object Declaration: File_TWatchEvent & File_TWatcher     */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), File,
    ENUM_EX(WatchEventKind, FILE_WATCH_EVENT_KIND_TABLE, QUALIFIED),

    STRUCT(WatchEvent,
        FIELDS(
            uint32_t events;
            int32_t watchId;
            char name[MODULE_CONST(File, Internal, WATCH_MAX_NAME_LEN)];
        )
    ),

    OBJECT(Watcher,
        FIELDS(
            intptr_t handle;
            void *state;
            uint32_t watchCount;
            int32_t nextWatchId;
            bool isRunning;
        ),
        OPERATION(Start, ()),
        OPERATION(Stop, ()),
        OPERATION(Add,
                  (const char *path, uint32_t eventMask, int32_t *outWatchId)),
        OPERATION(Remove, (int32_t watchId)),
        OPERATION(Poll,
                  (MODULE_TYPE(File, WatchEvent) *outEvents, size_t maxEvents,
                   size_t *outCount, int32_t timeoutMs)),
        OPERATION(Dispatch, (int32_t timeoutMs)),
        EVENT_PROCEDURE(Changed,
                        ((const MODULE_TYPE(File, WatchEvent) *, event))),
        CONST_PREDICATE_INLINE(IsRunning, (), {
          return self != NULL && self->isRunning;
        }),
        CONST_FUNCTION_INLINE(uint32_t, WatchCount, (), {
          return self != NULL ? self->watchCount : 0U;
        })
    )
));

#include "Impl/Watch.impl"

/* EOF */
