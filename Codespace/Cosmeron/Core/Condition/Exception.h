#pragma once

#include "../Module/Delegate/Delegate.h"
#include "../Module/Module.h"
#include "Status.h"
#include "Error.h"
#include "Panic.h"

#include <setjmp.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* ========================================================================== */
/* 1. Internal Constants & Thread-Local Defer Watermark Hooks                 */
/* ========================================================================== */

#if defined(CONDITION_DISABLE_FUNCTION_TABLE) &&                               \
    !defined(COSMERON_DISABLE_FT_Condition)
#define COSMERON_DISABLE_FT_Condition 1
#endif
#if defined(CONDITION_EXCEPTION_DISABLE_FUNCTION_TABLE) &&                     \
    !defined(COSMERON_DISABLE_FT_Condition_Exception)
#define COSMERON_DISABLE_FT_Condition_Exception 1
#endif

#define CONDITION_EXCEPTION_JMP_COL_NAME(NAME, VALUE) NAME
#define CONDITION_EXCEPTION_JMP_COL_VALUE(NAME, VALUE) VALUE
#define CONDITION_EXCEPTION_JMP_GET(FIELD, ROW)                                \
  PP_OP_CAT2(CONDITION_EXCEPTION_JMP_COL_, FIELD) ROW

#define CONDITION_EXCEPTION_JMP_TABLE(X) X((JMP_THROWN, 1))

COSMERON_PROTECTED(IENUM_DEF(Condition_Exception, Jmp, CONDITION_EXCEPTION_JMP_TABLE))

COSMERON_TLS_VAR(void *MODULE_IFUNC(Condition, Exception_DeferWatermark), NULL);
COSMERON_TLS_VAR(void (*MODULE_IFUNC(Condition, Exception_DeferUnwind))(void *), NULL);

/* ========================================================================== */
/* 2. Declarative Module: Condition (Exception_Scope, Delegates & Package)    */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Core), Condition,
    DELEGATE(
        PROCEDURE(Exception_Action, ()),
        PROCEDURE(Exception_Catcher,
                  (const MODULE_TYPE(Condition, Error) *error))
    ),
    STRUCT(Exception_Scope,
        FIELDS(
            MODULE_DELEGATE(Condition, Exception_Action) tryAction;
            MODULE_DELEGATE(Condition, Exception_Catcher) onCatch;
            MODULE_DELEGATE(Condition, Exception_Action) onFinally;
        )
    ),
    ISTRUCT(ExceptionFrame,
        FIELDS(
            jmp_buf env;
            struct MODULE_ITYPE(Condition, ExceptionFrame) *previous;
            void *deferWatermark;
            MODULE_TYPE(Condition, Error) error;
            bool threw;
            bool rethrow;
            MODULE_DELEGATE(Condition, Exception_Action) cleanup;
        )
    ),
    PACKAGE(Exception,
        OPERATION(Try,
                  (MODULE_DELEGATE(Condition, Exception_Action) action,
                   MODULE_TYPE(Condition, Error) *outError)),
        OPERATION(TryScope,
                  (MODULE_TYPE(Condition, Exception_Scope) scope,
                   MODULE_TYPE(Condition, Error) *outError)),
        PROCEDURE(RegisterCleanup,
                  (MODULE_DELEGATE(Condition, Exception_Action) cleanup)),
        PROCEDURE(Throw, (const MODULE_TYPE(Condition, Error) *error)),
        PROCEDURE(ThrowStatus,
                  (OPSTATUS status,
                   MODULE_TYPE(Condition, SourceLocation) location,
                   const char *message)),
        PROCEDURE(Rethrow, ()),
        FUNCTION(const MODULE_TYPE(Condition, Error) *, CurrentError, ()),
        PREDICATE(HasActiveFrame, ())
    )
));

#include "Impl/Exception.impl"

/* EOF */
