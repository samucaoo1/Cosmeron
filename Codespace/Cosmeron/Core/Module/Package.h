#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "Namespace.h"
#include "Common/Tuple.impl"
#include "Common/ComparisonEx.impl"
#include "Callable/Callable.h"
#include "Delegate/Delegate.h"
#include "Common/FunctionTable.impl"
#include "Common/Dispatch.impl"
#include "Common/Template.impl"
#include "Common/Scope.impl"

/* ============================================================
 * Package Declarative Framework (Core/Module/Package.h)
 * Handles collections of free functions (pure procedures,
 * operations, predicates, and functions) with optional FunctionTable.
 * ============================================================ */

/* ------------------------------------------------------------
 * 1. Invocation Helpers
 * ------------------------------------------------------------ */

#define COSMERON_MACRO_INTERNAL_PKG_CALL_0(PKG, FUNC_NAME) \
  (NS(PKG, GetFunctionTable)()->FUNC_NAME())

#define COSMERON_MACRO_INTERNAL_PKG_CALL_1(PKG, FUNC_NAME, ...) \
  (NS(PKG, GetFunctionTable)()->FUNC_NAME(__VA_ARGS__))

#define COSMERON_PACKAGE_API(...)                                              \
  PP_OP_CAT2(COSMERON_MACRO_INTERNAL_PKG_CALL_,                                \
             PP_HAS_MORE_THAN_2(__VA_ARGS__))(__VA_ARGS__)

#define COSMERON_PACKAGE_CALL(...) COSMERON_PACKAGE_API(__VA_ARGS__)

#define COSMERON_PACKAGE_CALL_0(PKG, FUNC_NAME)                                \
  (NS(PKG, GetFunctionTable)()->FUNC_NAME())

#define PACKAGE_API(...) COSMERON_PACKAGE_API(__VA_ARGS__)

/* Backwards-compatible package invocation aliases. */
#define PACKAGE_CALL(...) COSMERON_PACKAGE_CALL(__VA_ARGS__)

#define PACKAGE_CALL_0(PKG, FUNC_NAME) COSMERON_PACKAGE_CALL_0(PKG, FUNC_NAME)

/* ------------------------------------------------------------
 * 2. Internal Function Generators (Prototypes & Inlines)
 * ------------------------------------------------------------ */

#define COSMERON_MACRO_INTERNAL_PACKAGE_PROTO_C_0(PKG, R, N, P)                \
  typedef R NS(PKG, N, ret_t);                                               \
  struct NS(PKG, N, sig) {                                                   \
    PP_PARAMS_TO_FIELDS(P)                                                     \
  };                                                                           \
  static inline R NS(PKG, N)                                                 \
      COSMERON_MACRO_INTERNAL_PKG_EMIT_PARAMS(P);

#define COSMERON_MACRO_INTERNAL_PACKAGE_PROTO_C_1(PKG, R, N, P)                \
  COSMERON_MACRO_INTERNAL_PACKAGE_PROTO_C_0(PKG, R, N, P)

#define COSMERON_MACRO_INTERNAL_PACKAGE_PROTO_C_2(PKG, R, N, P)                \
  COSMERON_CALLABLE_FUNCTION(R, NS(PKG, N), P);

#define COSMERON_MACRO_INTERNAL_PACKAGE_PROTO_C_3(PKG, R, N, P)                \
  COSMERON_DELEGATE_PROCEDURE(NS(PKG, N), P);                                  \
  static inline OPSTATUS NS(PKG, N, Subscribe)(                                \
      COSMERON_TDELEGATE(NS(PKG, N)) listener);                                \
  static inline OPSTATUS NS(PKG, N, Unsubscribe)(                              \
      COSMERON_TDELEGATE(NS(PKG, N)) listener);                                \
  static inline void NS(PKG, N, Emit)                                          \
      COSMERON_MACRO_INTERNAL_PKG_EMIT_PARAMS(P);                              \
  static inline OPSTATUS NS(PKG, N, Clear)(void);                              \
  static inline uint8_t NS(PKG, N, Count)(void);                               \
  static inline uint8_t NS(PKG, N, Capacity)(void);

#define COSMERON_MACRO_INTERNAL_PACKAGE_PROTO_C_4(PKG, R, N, P)                \
  COSMERON_DELEGATE_OPERATION(NS(PKG, N), P);                                  \
  static inline OPSTATUS NS(PKG, N, Subscribe)(                                \
      COSMERON_TDELEGATE(NS(PKG, N)) listener);                                \
  static inline OPSTATUS NS(PKG, N, Unsubscribe)(                              \
      COSMERON_TDELEGATE(NS(PKG, N)) listener);                                \
  static inline OPSTATUS NS(PKG, N, Emit)                                      \
      COSMERON_MACRO_INTERNAL_PKG_EMIT_PARAMS(P);                              \
  static inline OPSTATUS NS(PKG, N, Clear)(void);                              \
  static inline uint8_t NS(PKG, N, Count)(void);                               \
  static inline uint8_t NS(PKG, N, Capacity)(void);

#define COSMERON_MACRO_INTERNAL_PACKAGE_GEN_PROTO_I(PKG, C, I, R, N, P, ...)  \
  PP_OP_CAT2(COSMERON_MACRO_INTERNAL_PACKAGE_PROTO_C_, C)(PKG, R, N, P)

#define COSMERON_MACRO_INTERNAL_PACKAGE_GEN_PROTO_TAG_0(PKG, M)               \
  COSMERON_MACRO_INTERNAL_UNWRAP_MEMBER(                                       \
      COSMERON_MACRO_INTERNAL_PACKAGE_GEN_PROTO_I, PKG, M)
#define COSMERON_MACRO_INTERNAL_PACKAGE_GEN_PROTO_TAG_1(PKG, M)               \
  COSMERON_MACRO_INTERNAL_UNWRAP_MEMBER(                                       \
      COSMERON_MACRO_INTERNAL_PACKAGE_GEN_PROTO_I, PKG, M)
#define COSMERON_MACRO_INTERNAL_PACKAGE_GEN_PROTO_TAG_3(PKG, M)               \
  COSMERON_MACRO_INTERNAL_UNWRAP_MEMBER(                                       \
      COSMERON_MACRO_INTERNAL_PACKAGE_GEN_PROTO_I, PKG, M)
#define COSMERON_MACRO_INTERNAL_PACKAGE_GEN_PROTO_TAG_4(PKG, M)               \
  COSMERON_MACRO_INTERNAL_UNWRAP_MEMBER(                                       \
      COSMERON_MACRO_INTERNAL_PACKAGE_GEN_PROTO_I, PKG, M)
#define COSMERON_MACRO_INTERNAL_PACKAGE_GEN_PROTO_TAG_107(PKG, M)
#define COSMERON_MACRO_INTERNAL_PACKAGE_GEN_PROTO_TAG_108(PKG, M)
#define COSMERON_MACRO_INTERNAL_PACKAGE_GEN_PROTO_TAG_109(PKG, M)
#define COSMERON_MACRO_INTERNAL_PACKAGE_GEN_PROTO_TAG_110(PKG, M)
#define COSMERON_MACRO_INTERNAL_PACKAGE_GEN_PROTO_TAG_111(PKG, M)
#define COSMERON_MACRO_INTERNAL_PACKAGE_GEN_PROTO_TAG_112(PKG, M)
#define COSMERON_MACRO_INTERNAL_PACKAGE_GEN_PROTO_TAG_113(PKG, M)
#define COSMERON_MACRO_INTERNAL_PACKAGE_GEN_PROTO_TAG_114(PKG, M)
#define COSMERON_MACRO_INTERNAL_PACKAGE_GEN_PROTO_TAG_115(PKG, M)             \
  PP_FOREACH_D2_CTX(COSMERON_INTERNAL_SCOPE_CALLABLE_MEMBER, PKG,              \
                    PP_UNWRAP PP_SEQ_GET_2 M)
#define COSMERON_MACRO_INTERNAL_PACKAGE_GEN_PROTO_TAG_116(PKG, M)             \
  PP_FOREACH_D2_CTX(COSMERON_INTERNAL_SCOPE_DELEGATE_MEMBER, PKG,              \
                    PP_UNWRAP PP_SEQ_GET_2 M)
#define COSMERON_MACRO_INTERNAL_PACKAGE_GEN_PROTO_TAG_117(PKG, M)

#define COSMERON_MACRO_INTERNAL_PACKAGE_GEN_PROTO_NORM(PKG, M)                \
  PP_OP_CAT2(COSMERON_MACRO_INTERNAL_PACKAGE_GEN_PROTO_TAG_, PP_SEQ_GET_1 M)(PKG, M)
#define COSMERON_MACRO_INTERNAL_PACKAGE_GEN_PROTO(PKG, M)                     \
  COSMERON_MACRO_INTERNAL_PACKAGE_GEN_PROTO_NORM(                              \
      PKG, COSMERON_INTERNAL_NORM(M))

#define COSMERON_MACRO_INTERNAL_PKG_EVENT_INLINE_PROC(PKG, CAP, N, P, ARGS)    \
  _Static_assert((CAP) <= 16, "Cosmeron Event capacity cannot exceed 16 slots");\
  static COSMERON_MAYBE_UNUSED struct {                                         \
    uint8_t count;                                                             \
    COSMERON_TDELEGATE(NS(PKG, N))                                             \
    listeners[COSMERON_EVENT_NORMALIZE_CAPACITY(CAP)];                         \
  } NS(PKG, event, N);                                                         \
  static inline COSMERON_MAYBE_UNUSED OPSTATUS NS(PKG, N, Subscribe)(          \
      COSMERON_TDELEGATE(NS(PKG, N)) listener) {                               \
    if (!COSMERON_DELEGATE_IS_VALID(listener))                                 \
      return COSMERON_STATUS_CONST(INVALID_ARGUMENT);                          \
    if (NS(PKG, event, N).count >= COSMERON_EVENT_NORMALIZE_CAPACITY(CAP)) {   \
      return COSMERON_STATUS_CONST(OUT_OF_RANGE);                              \
    }                                                                          \
    NS(PKG, event, N).listeners[NS(PKG, event, N).count++] = listener;         \
    return COSMERON_STATUS_CONST(SUCCESS);                                     \
  }                                                                            \
  static inline COSMERON_MAYBE_UNUSED OPSTATUS NS(PKG, N, Unsubscribe)(        \
      COSMERON_TDELEGATE(NS(PKG, N)) listener) {                               \
    for (uint8_t i = 0; i < NS(PKG, event, N).count; ++i) {                   \
      if (NS(PKG, event, N).listeners[i].function == listener.function &&      \
          NS(PKG, event, N).listeners[i].context == listener.context) {        \
        for (uint8_t j = i; j + 1 < NS(PKG, event, N).count; ++j) {           \
          NS(PKG, event, N).listeners[j] = NS(PKG, event, N).listeners[j + 1]; \
        }                                                                      \
        NS(PKG, event, N).count--;                                             \
        return COSMERON_STATUS_CONST(SUCCESS);                                 \
      }                                                                        \
    }                                                                          \
    return COSMERON_STATUS_CONST(NOT_FOUND);                                   \
  }                                                                            \
  static inline COSMERON_MAYBE_UNUSED void NS(PKG, N, Emit)                    \
      COSMERON_MACRO_INTERNAL_PKG_EMIT_PARAMS(P) {                             \
    if (NS(PKG, event, N).count == 0) return;                                  \
    uint8_t activeCount = NS(PKG, event, N).count;                             \
    COSMERON_TDELEGATE(NS(PKG, N))                                             \
    snapshot[COSMERON_EVENT_NORMALIZE_CAPACITY(CAP)];                          \
    for (uint8_t i = 0; i < activeCount; ++i) {                                \
      snapshot[i] = NS(PKG, event, N).listeners[i];                            \
    }                                                                          \
    for (uint8_t i = 0; i < activeCount; ++i) {                                \
      COSMERON_MACRO_INTERNAL_EV_INVOKE(snapshot[i], ARGS);                    \
    }                                                                          \
  }                                                                            \
  static inline COSMERON_MAYBE_UNUSED OPSTATUS NS(PKG, N, Clear)(void) {       \
    NS(PKG, event, N).count = 0;                                               \
    return COSMERON_STATUS_CONST(SUCCESS);                                     \
  }                                                                            \
  static inline COSMERON_MAYBE_UNUSED uint8_t NS(PKG, N, Count)(void) {        \
    return NS(PKG, event, N).count;                                            \
  }                                                                            \
  static inline COSMERON_MAYBE_UNUSED uint8_t NS(PKG, N, Capacity)(void) {     \
    return (uint8_t)COSMERON_EVENT_NORMALIZE_CAPACITY(CAP);                    \
  }

#define COSMERON_MACRO_INTERNAL_PKG_EVENT_INLINE_OP(PKG, CAP, N, P, ARGS)      \
  _Static_assert((CAP) <= 16, "Cosmeron Event capacity cannot exceed 16 slots");\
  static COSMERON_MAYBE_UNUSED struct {                                         \
    uint8_t count;                                                             \
    COSMERON_TDELEGATE(NS(PKG, N))                                             \
    listeners[COSMERON_EVENT_NORMALIZE_CAPACITY(CAP)];                         \
  } NS(PKG, event, N);                                                         \
  static inline COSMERON_MAYBE_UNUSED OPSTATUS NS(PKG, N, Subscribe)(          \
      COSMERON_TDELEGATE(NS(PKG, N)) listener) {                               \
    if (!COSMERON_DELEGATE_IS_VALID(listener))                                 \
      return COSMERON_STATUS_CONST(INVALID_ARGUMENT);                          \
    if (NS(PKG, event, N).count >= COSMERON_EVENT_NORMALIZE_CAPACITY(CAP)) {   \
      return COSMERON_STATUS_CONST(OUT_OF_RANGE);                              \
    }                                                                          \
    NS(PKG, event, N).listeners[NS(PKG, event, N).count++] = listener;         \
    return COSMERON_STATUS_CONST(SUCCESS);                                     \
  }                                                                            \
  static inline COSMERON_MAYBE_UNUSED OPSTATUS NS(PKG, N, Unsubscribe)(        \
      COSMERON_TDELEGATE(NS(PKG, N)) listener) {                               \
    for (uint8_t i = 0; i < NS(PKG, event, N).count; ++i) {                   \
      if (NS(PKG, event, N).listeners[i].function == listener.function &&      \
          NS(PKG, event, N).listeners[i].context == listener.context) {        \
        for (uint8_t j = i; j + 1 < NS(PKG, event, N).count; ++j) {           \
          NS(PKG, event, N).listeners[j] = NS(PKG, event, N).listeners[j + 1]; \
        }                                                                      \
        NS(PKG, event, N).count--;                                             \
        return COSMERON_STATUS_CONST(SUCCESS);                                 \
      }                                                                        \
    }                                                                          \
    return COSMERON_STATUS_CONST(NOT_FOUND);                                   \
  }                                                                            \
  static inline COSMERON_MAYBE_UNUSED OPSTATUS NS(PKG, N, Emit)                \
      COSMERON_MACRO_INTERNAL_PKG_EMIT_PARAMS(P) {                             \
    if (NS(PKG, event, N).count == 0) return COSMERON_STATUS_CONST(SUCCESS);   \
    uint8_t activeCount = NS(PKG, event, N).count;                             \
    COSMERON_TDELEGATE(NS(PKG, N))                                             \
    snapshot[COSMERON_EVENT_NORMALIZE_CAPACITY(CAP)];                          \
    for (uint8_t i = 0; i < activeCount; ++i) {                                \
      snapshot[i] = NS(PKG, event, N).listeners[i];                            \
    }                                                                          \
    for (uint8_t i = 0; i < activeCount; ++i) {                                \
      OPSTATUS status = COSMERON_MACRO_INTERNAL_EV_INVOKE(snapshot[i], ARGS);  \
      if (status != COSMERON_STATUS_CONST(SUCCESS)) {                          \
        return status;                                                         \
      }                                                                        \
    }                                                                          \
    return COSMERON_STATUS_CONST(SUCCESS);                                     \
  }                                                                            \
  static inline COSMERON_MAYBE_UNUSED OPSTATUS NS(PKG, N, Clear)(void) {       \
    NS(PKG, event, N).count = 0;                                               \
    return COSMERON_STATUS_CONST(SUCCESS);                                     \
  }                                                                            \
  static inline COSMERON_MAYBE_UNUSED uint8_t NS(PKG, N, Count)(void) {        \
    return NS(PKG, event, N).count;                                            \
  }                                                                            \
  static inline COSMERON_MAYBE_UNUSED uint8_t NS(PKG, N, Capacity)(void) {     \
    return (uint8_t)COSMERON_EVENT_NORMALIZE_CAPACITY(CAP);                    \
  }

#define COSMERON_MACRO_INTERNAL_PACKAGE_INLINE_DEF_0(PKG, C, R, N, P, ...)
#define COSMERON_MACRO_INTERNAL_PACKAGE_INLINE_DEF_1(PKG, C, R, N, P, ...)     \
  static inline COSMERON_MAYBE_UNUSED R NS(PKG, N)                             \
      COSMERON_MACRO_INTERNAL_PKG_EMIT_PARAMS(P) __VA_ARGS__

#define COSMERON_MACRO_INTERNAL_PACKAGE_GEN_INLINE_C_0(PKG, I, R, N, P, ...)  \
  PP_OP_CAT2(COSMERON_MACRO_INTERNAL_PACKAGE_INLINE_DEF_, I)(PKG, 0, R, N, P,  \
                                                             __VA_ARGS__)
#define COSMERON_MACRO_INTERNAL_PACKAGE_GEN_INLINE_C_1(PKG, I, R, N, P, ...)  \
  PP_OP_CAT2(COSMERON_MACRO_INTERNAL_PACKAGE_INLINE_DEF_, I)(PKG, 1, R, N, P,  \
                                                             __VA_ARGS__)
#define COSMERON_MACRO_INTERNAL_PACKAGE_GEN_INLINE_C_2(PKG, I, R, N, P, ...)
#define COSMERON_MACRO_INTERNAL_PACKAGE_GEN_INLINE_C_3(PKG, I, R, N, P, ...)  \
  COSMERON_MACRO_INTERNAL_PKG_EVENT_INLINE_PROC(PKG, I, N, P, __VA_ARGS__)
#define COSMERON_MACRO_INTERNAL_PACKAGE_GEN_INLINE_C_4(PKG, I, R, N, P, ...)  \
  COSMERON_MACRO_INTERNAL_PKG_EVENT_INLINE_OP(PKG, I, N, P, __VA_ARGS__)

#define COSMERON_MACRO_INTERNAL_PACKAGE_GEN_INLINE_I(PKG, C, I, R, N, P, ...)\
  PP_OP_CAT2(COSMERON_MACRO_INTERNAL_PACKAGE_GEN_INLINE_C_, C)(PKG, I, R, N,   \
                                                               P, __VA_ARGS__)

#define COSMERON_MACRO_INTERNAL_PKG_GEN_INLINE_TAG_0(PKG, M)                  \
  COSMERON_MACRO_INTERNAL_UNWRAP_MEMBER(                                       \
      COSMERON_MACRO_INTERNAL_PACKAGE_GEN_INLINE_I, PKG, M)
#define COSMERON_MACRO_INTERNAL_PKG_GEN_INLINE_TAG_1(PKG, M)                  \
  COSMERON_MACRO_INTERNAL_UNWRAP_MEMBER(                                       \
      COSMERON_MACRO_INTERNAL_PACKAGE_GEN_INLINE_I, PKG, M)
#define COSMERON_MACRO_INTERNAL_PKG_GEN_INLINE_TAG_3(PKG, M)                  \
  COSMERON_MACRO_INTERNAL_UNWRAP_MEMBER(                                       \
      COSMERON_MACRO_INTERNAL_PACKAGE_GEN_INLINE_I, PKG, M)
#define COSMERON_MACRO_INTERNAL_PKG_GEN_INLINE_TAG_4(PKG, M)                  \
  COSMERON_MACRO_INTERNAL_UNWRAP_MEMBER(                                       \
      COSMERON_MACRO_INTERNAL_PACKAGE_GEN_INLINE_I, PKG, M)
#define COSMERON_MACRO_INTERNAL_PKG_GEN_INLINE_TAG_107(PKG, M)
#define COSMERON_MACRO_INTERNAL_PKG_GEN_INLINE_TAG_108(PKG, M)
#define COSMERON_MACRO_INTERNAL_PKG_GEN_INLINE_TAG_109(PKG, M)
#define COSMERON_MACRO_INTERNAL_PKG_GEN_INLINE_TAG_110(PKG, M)
#define COSMERON_MACRO_INTERNAL_PKG_GEN_INLINE_TAG_111(PKG, M)
#define COSMERON_MACRO_INTERNAL_PKG_GEN_INLINE_TAG_112(PKG, M)
#define COSMERON_MACRO_INTERNAL_PKG_GEN_INLINE_TAG_113(PKG, M)
#define COSMERON_MACRO_INTERNAL_PKG_GEN_INLINE_TAG_114(PKG, M)
#define COSMERON_MACRO_INTERNAL_PKG_GEN_INLINE_TAG_115(PKG, M)
#define COSMERON_MACRO_INTERNAL_PKG_GEN_INLINE_TAG_116(PKG, M)
#define COSMERON_MACRO_INTERNAL_PKG_GEN_INLINE_TAG_117(PKG, M)

#define COSMERON_MACRO_INTERNAL_PACKAGE_GEN_INLINE_NORM(PKG, M)                \
  PP_OP_CAT2(COSMERON_MACRO_INTERNAL_PKG_GEN_INLINE_TAG_, PP_SEQ_GET_1 M)(PKG, M)
#define COSMERON_MACRO_INTERNAL_PACKAGE_GEN_INLINE(PKG, M)                     \
  COSMERON_MACRO_INTERNAL_PACKAGE_GEN_INLINE_NORM(                             \
      PKG, COSMERON_INTERNAL_NORM(M))

/* ------------------------------------------------------------
 * 3. Top-Level PACKAGE Declarator
 * ------------------------------------------------------------ */

#define COSMERON_INTERNAL_PACKAGE_DEF_WITH_FT(PKG, ...)                        \
  PP_FOREACH_CTX(COSMERON_MACRO_INTERNAL_PACKAGE_GEN_PROTO, PKG, __VA_ARGS__)   \
  struct NS(PKG, FunctionTable) {                                             \
    int _reserved;                                                              \
    PP_FOREACH_CTX(COSMERON_MACRO_INTERNAL_PKG_FT_FIELD, PKG, __VA_ARGS__)      \
  };                                                                            \
  typedef struct NS(PKG, FunctionTable) NS(PKG, FunctionTable);             \
  PP_FOREACH_CTX(COSMERON_MACRO_INTERNAL_PACKAGE_GEN_INLINE, PKG, __VA_ARGS__)  \
  static inline COSMERON_MAYBE_UNUSED const struct NS(PKG, FunctionTable) *    \
      NS(PKG, GetFunctionTable)(void) {                                            \
    static const struct NS(PKG, FunctionTable) table = {                      \
        ._reserved = 0,                                                         \
        PP_FOREACH_CTX(                                                         \
            COSMERON_MACRO_INTERNAL_PKG_FT_ENTRY, PKG, __VA_ARGS__)};          \
    return &table;                                                              \
  }                                                                             \
  typedef int NS(_cosmeron_package_semi, PKG, __LINE__)

#define COSMERON_INTERNAL_PACKAGE_DEF_NO_FT(PKG, ...)                          \
  PP_FOREACH_CTX(COSMERON_MACRO_INTERNAL_PACKAGE_GEN_PROTO, PKG, __VA_ARGS__)   \
  PP_FOREACH_CTX(COSMERON_MACRO_INTERNAL_PACKAGE_GEN_INLINE, PKG, __VA_ARGS__)  \
  typedef int NS(_cosmeron_package_semi, PKG, __LINE__)

#define COSMERON_PACKAGE_DEF(PKG, ...)                                         \
  PP_IIF(COSMERON_INTERNAL_STANDALONE_PKG_FT_DISABLED(PKG, (__VA_ARGS__)),     \
         COSMERON_INTERNAL_PACKAGE_DEF_NO_FT,                                  \
         COSMERON_INTERNAL_PACKAGE_DEF_WITH_FT)(PKG, __VA_ARGS__)

#ifdef COSMERON_SHORT_MACROS
#define PACKAGE_DEF(PKG, ...) COSMERON_PACKAGE_DEF(PKG, __VA_ARGS__)
#endif

#ifdef COSMERON_SHORT_MACROS
#define PACKAGE(PKG, ...) COSMERON_PACKAGE_DEF(PKG, __VA_ARGS__)
#endif

/* ------------------------------------------------------------
 * 4. Package Implementation Finalizer
 * ------------------------------------------------------------ */

#define COSMERON_PACKAGE_IMPLEMENT(PKG)                                        \
  typedef int NS(_cosmeron_package_implemented, PKG, __LINE__)

#define PACKAGE_IMPLEMENT(PKG) COSMERON_PACKAGE_IMPLEMENT(PKG)

/* EOF */
