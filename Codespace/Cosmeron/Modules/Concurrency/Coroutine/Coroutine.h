#pragma once

#include "../Impl/Common.inc"

/* ========================================================================== */
/* CoroutineState X-Macro Table                                               */
/* ========================================================================== */

#define CONCURRENCY_COROUTINE_STATE_COL_NAME(NAME, VALUE) NAME
#define CONCURRENCY_COROUTINE_STATE_COL_VALUE(NAME, VALUE) VALUE
#define CONCURRENCY_COROUTINE_STATE_GET(FIELD, ROW)                            \
  PP_OP_CAT2(CONCURRENCY_COROUTINE_STATE_COL_, FIELD) ROW

#define CONCURRENCY_COROUTINE_STATE_TABLE(X)                                   \
  X((READY, 0))                                                                \
  X((RUNNING, 1))                                                              \
  X((SUSPENDED, 2))                                                            \
  X((FINISHED, 3))

/* ========================================================================== */
/* Forward Declaration, Delegate & Object Declaration: Concurrency_TCoroutine */
/* ========================================================================== */

FORWARD_OBJECT(Concurrency, Coroutine);

COSMERON_PROTECTED(DELEGATE_PROCEDURE(
    ConcurrencyCoroutine, (MODULE_TYPE(Concurrency, Coroutine) *coroutine)));

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Concurrency,
    ENUM_EX(CoroutineState, CONCURRENCY_COROUTINE_STATE_TABLE, QUALIFIED),

    OBJECT(Coroutine,
        FIELDS(
            TDELEGATE(ConcurrencyCoroutine) entry;
            uint32_t continuation;
            MODULE_ENUM(Concurrency, CoroutineState) state;
        ),
        OPERATION(Create, (TDELEGATE(ConcurrencyCoroutine) entry)),
        OPERATION(Resume, ()),
        OPERATION(Reset, ()),
        CONST_OPERATION(GetState,
                        (MODULE_ENUM(Concurrency, CoroutineState) *outState)),
        CONST_PREDICATE(IsReady, ()),
        CONST_PREDICATE(IsRunning, ()),
        CONST_PREDICATE(IsSuspended, ()),
        CONST_PREDICATE(IsFinished, ())
    )
));

#include "Impl/Coroutine.impl"

/* ========================================================================== */
/* Coroutine Execution & Control-Flow Macros (Duff's Device)                  */
/* ========================================================================== */

#define COROUTINE_BEGIN(SELF)                                                  \
  do {                                                                         \
    MODULE_TYPE(Concurrency, Coroutine) *_coroutine = (SELF);                  \
    if (_coroutine == NULL ||                                                  \
        _coroutine->state ==                                                   \
            MODULE_CONST(Concurrency, CoroutineState, FINISHED)) {             \
      return;                                                                  \
    }                                                                          \
    _coroutine->state = MODULE_CONST(Concurrency, CoroutineState, RUNNING);    \
    switch (_coroutine->continuation) {                                        \
    case 0U:

#define COROUTINE_YIELD(SELF)                                                  \
  do {                                                                         \
    (void)(SELF);                                                              \
    _coroutine->continuation = (uint32_t)__LINE__;                             \
    _coroutine->state = MODULE_CONST(Concurrency, CoroutineState, SUSPENDED);  \
    return;                                                                    \
  case __LINE__:;                                                              \
  } while (0)

#define COROUTINE_END(SELF)                                                    \
    default:                                                                   \
      break;                                                                   \
    }                                                                          \
    (void)(SELF);                                                              \
    _coroutine->continuation = 0U;                                             \
    _coroutine->state = MODULE_CONST(Concurrency, CoroutineState, FINISHED);   \
    return;                                                                    \
  } while (0)

/* EOF */
