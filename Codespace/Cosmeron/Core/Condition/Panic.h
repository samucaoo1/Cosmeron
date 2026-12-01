#pragma once

#include "../Diagnostic/Stacktrace.h"
#include "../Module/Delegate/Delegate.h"
#include "../Module/Module.h"
#include "Status.h"
#include "../Preprocessor/Compiling.inc"
#include "../Preprocessor/Operations.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* ========================================================================== */
/* 1. Panic Kind Table                                                        */
/* ========================================================================== */

#define PANIC_KIND_COL_NAME(NAME, MESSAGE) NAME
#define PANIC_KIND_COL_MESSAGE(NAME, MESSAGE) MESSAGE
#define PANIC_KIND_GET(FIELD, ROW) PP_OP_CAT2(PANIC_KIND_COL_, FIELD) ROW

#define PANIC_KIND_TABLE(X) \
  X((PANIC,       "Explicit panic")) \
  X((ASSERT,      "Development assertion failed")) \
  X((VERIFY,      "Runtime verification failed")) \
  X((ENSURE,      "Precondition contract failed")) \
  X((UNREACHABLE, "Unreachable code path executed"))

/* ========================================================================== */
/* 2. Declarative Module: Condition (SourceLocation, PanicKind, Panic)        */
/* ========================================================================== */

#if defined(CONDITION_DISABLE_FUNCTION_TABLE) &&                               \
    !defined(COSMERON_DISABLE_FT_Condition)
#define COSMERON_DISABLE_FT_Condition 1
#endif
#if defined(CONDITION_PANIC_DISABLE_FUNCTION_TABLE) &&                         \
    !defined(COSMERON_DISABLE_FT_Condition_Panic)
#define COSMERON_DISABLE_FT_Condition_Panic 1
#endif

COSMERON_PROTECTED(MODULE(DOMAIN(Core), Condition,
    ENUM_EX(PanicKind, PANIC_KIND_TABLE, NAME_ONLY),
    STRUCT(SourceLocation,
        FIELDS(
            const char *file;
            uint32_t line;
            const char *function;
        )
    ),
    STRUCT(Panic_Info,
        FIELDS(
            MODULE_ENUM(Condition, PanicKind) kind;
            const char *message;
            const char *expression;
            MODULE_TYPE(Condition, SourceLocation) location;
        )
    ),
    PACKAGE(Panic,
        DELEGATE(
            PROCEDURE(Handler, (const MODULE_TYPE(Condition, Panic_Info) *info))
        ),
        PROCEDURE(SetHandler, (MODULE_DELEGATE(Condition, Panic, Handler) handler)),
        FUNCTION(MODULE_DELEGATE(Condition, Panic, Handler), GetHandler, ()),
        PROCEDURE(ResetHandler, ()),
        FUNCTION(const char *, KindName, (MODULE_ENUM(Condition, PanicKind) kind)),
        FUNCTION(const char *, KindMessage, (MODULE_ENUM(Condition, PanicKind) kind)),
        PROCEDURE(Trigger, (MODULE_ENUM(Condition, PanicKind) kind,
                            const char *message, const char *expression,
                            MODULE_TYPE(Condition, SourceLocation) location)),
        PROCEDURE(Now, (const char *message,
                        MODULE_TYPE(Condition, SourceLocation) location)),
        PROCEDURE(Unreachable,
                  (MODULE_TYPE(Condition, SourceLocation) location)),
        PROCEDURE(Verify, (bool condition, const char *message,
                           MODULE_TYPE(Condition, SourceLocation) location)),
        PROCEDURE(Ensure, (bool condition, const char *message,
                           MODULE_TYPE(Condition, SourceLocation) location)),
        PROCEDURE(Assert, (bool condition, const char *expression,
                           MODULE_TYPE(Condition, SourceLocation) location))
    )
));

/* ========================================================================== */
/* 3. Canonical Source Location & Debug Assertion Macros                      */
/* ========================================================================== */

#define COSMERON_WHERE                                                         \
  ((COSMERON_TYPE(Condition, SourceLocation)){                                 \
      .file = __FILE__, .line = (uint32_t)__LINE__, .function = __func__})

#if defined(COSMERON_DISABLE_DEBUG_ASSERT)
#define COSMERON_ASSERT(condition)                                             \
  do {                                                                         \
    (void)(0 && (condition));                                                  \
  } while (0)
#else
#define COSMERON_ASSERT(condition)                                             \
  do {                                                                         \
    if (!(condition)) {                                                        \
      COSMERON_FUNC(Condition, Panic, Trigger)(                                \
          COSMERON_CONST(Condition, ASSERT), "Assertion failed: " #condition,  \
          #condition, COSMERON_WHERE);                                         \
    }                                                                          \
  } while (0)
#endif

#include "Impl/Panic.impl"

/* EOF */
