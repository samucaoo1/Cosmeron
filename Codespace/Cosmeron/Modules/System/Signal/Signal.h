#pragma once

#include "../Impl/Common.inc"

/* ========================================================================== */
/* SignalKind X-Macro Table                                                   */
/* ========================================================================== */

#define SYSTEM_SIGNAL_KIND_COL_NAME(NAME, VALUE) NAME
#define SYSTEM_SIGNAL_KIND_COL_VALUE(NAME, VALUE) VALUE
#define SYSTEM_SIGNAL_KIND_GET(FIELD, ROW)                                     \
  PP_OP_CAT2(SYSTEM_SIGNAL_KIND_COL_, FIELD) ROW

#define SYSTEM_SIGNAL_KIND_TABLE(X)                                            \
  X((NONE, 0))                                                                 \
  X((INTERRUPT, 1))                                                            \
  X((TERMINATE, 2))                                                            \
  X((HANGUP, 3))                                                               \
  X((QUIT, 4))                                                                 \
  X((USER1, 5))                                                                \
  X((USER2, 6))                                                                \
  X((PIPE, 7))                                                                 \
  X((CHILD, 8))                                                                \
  X((ALARM, 9))

/* ========================================================================== */
/* Delegate Declaration: SystemSignalHandler                                  */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), System,
    ENUM_EX(SignalKind, SYSTEM_SIGNAL_KIND_TABLE, QUALIFIED)
));

COSMERON_PROTECTED(DELEGATE_PROCEDURE(
    SystemSignalHandler, (MODULE_ENUM(System, SignalKind) signal)));

/* ========================================================================== */
/* Package Declaration: System_Signal                                         */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), System,
    PACKAGE(Signal,
        OPERATION(Watch, (MODULE_ENUM(System, SignalKind) signal)),
        OPERATION(Unwatch, (MODULE_ENUM(System, SignalKind) signal)),
        OPERATION(Ignore, (MODULE_ENUM(System, SignalKind) signal)),
        OPERATION(Raise, (MODULE_ENUM(System, SignalKind) signal)),
        PREDICATE(HasPending, (MODULE_ENUM(System, SignalKind) signal)),
        PREDICATE(Consume, (MODULE_ENUM(System, SignalKind) signal)),
        FUNCTION(uint32_t, ConsumeMask, (void)),
        OPERATION(Dispatch, (TDELEGATE(SystemSignalHandler) handler)),
        OPERATION(EnableWakeupPipe, (intptr_t *outReadHandle)),
        PROCEDURE(DisableWakeupPipe, (void)),
        PROCEDURE(DrainWakeupPipe, (void))
    )
));

#include "Impl/Signal.impl"

/* EOF */
