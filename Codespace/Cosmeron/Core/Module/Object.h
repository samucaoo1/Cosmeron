#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "Callable/Callable.h"
#include "Delegate/Delegate.h"
#include "Common/ComparisonEx.impl"
#include "Common/Dispatch.impl"
#include "Common/FunctionTable.impl"
#include "Common/Template.impl"
#include "Common/Tuple.impl"
#include "Namespace.h"

/* ============================================================
 * Object Declarative Framework (Core/Module/Object.h)
 * Handles object structs, receivers, inline methods, and function tables.
 * ============================================================ */

/* ------------------------------------------------------------
 * 1. Invocation & Casting Helpers
 * ------------------------------------------------------------ */

#define COSMERON_OBJECT_AS(OBJ, TARGET_TYPE) ((TARGET_TYPE *)(OBJ))
#define OBJECT_AS(OBJ, TARGET_TYPE) COSMERON_OBJECT_AS(OBJ, TARGET_TYPE)

#define COSMERON_MACRO_INTERNAL_OBJECT_API_0(OBJ, METHOD_NAME)                 \
  ((OBJ)->api->METHOD_NAME(OBJ))

#define COSMERON_MACRO_INTERNAL_OBJECT_API_1(OBJ, METHOD_NAME, ...)            \
  ((OBJ)->api->METHOD_NAME((OBJ), __VA_ARGS__))

#define COSMERON_API(...)                                                      \
  PP_OP_CAT2(COSMERON_MACRO_INTERNAL_OBJECT_API_,                              \
             PP_HAS_MORE_THAN_2(__VA_ARGS__))(__VA_ARGS__)

#define COSMERON_OBJECT_CALL_0(OBJ, METHOD_NAME)                               \
  COSMERON_API(OBJ, METHOD_NAME)
#define COSMERON_OBJECT_CALL(...) COSMERON_API(__VA_ARGS__)

#define API(...) COSMERON_API(__VA_ARGS__)

/* Backwards-compatible object invocation aliases. */
#define OBJECT_CALL_0(OBJ, METHOD_NAME) COSMERON_OBJECT_CALL_0(OBJ, METHOD_NAME)
#define OBJECT_CALL(...) COSMERON_OBJECT_CALL(__VA_ARGS__)

/* ------------------------------------------------------------
 * 2. Internal Method Generators (Prototypes & Inlines)
 * ------------------------------------------------------------ */

#define COSMERON_MACRO_INTERNAL_OBJECT_GEN_PROTO_C_0(CLASS, R, N, P)           \
  typedef R NS(CLASS, N, ret_t);                                               \
  typedef CLASS NS(CLASS, N, self_t);                                          \
  struct NS(CLASS, N, sig) {                                                   \
    PP_PARAMS_TO_FIELDS(P)                                                     \
  };                                                                           \
  static inline R NS(CLASS, N)                                                 \
      COSMERON_MACRO_INTERNAL_OBJ_EMIT_PARAMS(CLASS, 0, P);

#define COSMERON_MACRO_INTERNAL_OBJECT_GEN_PROTO_C_1(CLASS, R, N, P)           \
  typedef R NS(CLASS, N, ret_t);                                               \
  typedef const CLASS NS(CLASS, N, self_t);                                    \
  struct NS(CLASS, N, sig) {                                                   \
    PP_PARAMS_TO_FIELDS(P)                                                     \
  };                                                                           \
  static inline R NS(CLASS, N)                                                 \
      COSMERON_MACRO_INTERNAL_OBJ_EMIT_PARAMS(CLASS, 1, P);

#define COSMERON_MACRO_INTERNAL_OBJECT_GEN_PROTO_C_2(CLASS, R, N, P)           \
  COSMERON_CALLABLE_FUNCTION(R, NS(CLASS, N), P);

#define COSMERON_MACRO_INTERNAL_OBJECT_GEN_PROTO_C_3(CLASS, R, N, P)           \
  COSMERON_DELEGATE_PROCEDURE(NS(CLASS, N), P);                                \
  typedef CLASS NS(CLASS, N, self_t);                                          \
  typedef R NS(CLASS, N, arg0_t);                                              \
  static inline COSMERON_MAYBE_UNUSED OPSTATUS NS(CLASS, N, Subscribe)(        \
      CLASS * self, COSMERON_TDELEGATE(NS(CLASS, N)) listener);                \
  static inline COSMERON_MAYBE_UNUSED OPSTATUS NS(CLASS, N, Unsubscribe)(      \
      CLASS * self, COSMERON_TDELEGATE(NS(CLASS, N)) listener);                \
  static inline COSMERON_MAYBE_UNUSED void NS(CLASS, N, Emit)                  \
      COSMERON_MACRO_INTERNAL_OBJ_EMIT_PARAMS(CLASS, 0, P);                    \
  static inline COSMERON_MAYBE_UNUSED OPSTATUS NS(CLASS, N, Clear)(            \
      CLASS * self);                                                           \
  static inline COSMERON_MAYBE_UNUSED uint8_t NS(CLASS, N, Count)(             \
      const CLASS *self);                                                      \
  static inline COSMERON_MAYBE_UNUSED uint8_t NS(CLASS, N, Capacity)(          \
      const CLASS *self);

#define COSMERON_MACRO_INTERNAL_OBJECT_GEN_PROTO_C_4(CLASS, R, N, P)           \
  COSMERON_DELEGATE_OPERATION(NS(CLASS, N), P);                                \
  typedef CLASS NS(CLASS, N, self_t);                                          \
  typedef R NS(CLASS, N, arg0_t);                                              \
  static inline COSMERON_MAYBE_UNUSED OPSTATUS NS(CLASS, N, Subscribe)(        \
      CLASS * self, COSMERON_TDELEGATE(NS(CLASS, N)) listener);                \
  static inline COSMERON_MAYBE_UNUSED OPSTATUS NS(CLASS, N, Unsubscribe)(      \
      CLASS * self, COSMERON_TDELEGATE(NS(CLASS, N)) listener);                \
  static inline COSMERON_MAYBE_UNUSED OPSTATUS NS(CLASS, N, Emit)              \
      COSMERON_MACRO_INTERNAL_OBJ_EMIT_PARAMS(CLASS, 0, P);                    \
  static inline COSMERON_MAYBE_UNUSED OPSTATUS NS(CLASS, N, Clear)(            \
      CLASS * self);                                                           \
  static inline COSMERON_MAYBE_UNUSED uint8_t NS(CLASS, N, Count)(             \
      const CLASS *self);                                                      \
  static inline COSMERON_MAYBE_UNUSED uint8_t NS(CLASS, N, Capacity)(          \
      const CLASS *self);

#define COSMERON_MACRO_INTERNAL_OBJECT_GEN_PROTO_C_5(CLASS, R, N, P)           \
  typedef R NS(CLASS, N, ret_t);                                               \
  typedef const CLASS NS(CLASS, N, self_t);                                    \
  struct NS(CLASS, N, sig) {                                                   \
    PP_PARAMS_TO_FIELDS(P)                                                     \
  };                                                                           \
  static inline COSMERON_MAYBE_UNUSED CMPOUT NS(CLASS, N)(                     \
      const CLASS *self, const void *other);

#define COSMERON_MACRO_INTERNAL_OBJECT_GEN_PROTO_I(CLASS, C, I, R, N, P, ...)  \
  PP_OP_CAT2(COSMERON_MACRO_INTERNAL_OBJECT_GEN_PROTO_C_, C)(CLASS, R, N, P)

#define COSMERON_MACRO_INTERNAL_OBJECT_GEN_PROTO_TAG_0(CLASS, M)               \
  COSMERON_MACRO_INTERNAL_UNWRAP_MEMBER(                                       \
      COSMERON_MACRO_INTERNAL_OBJECT_GEN_PROTO_I, CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJECT_GEN_PROTO_TAG_1(CLASS, M)               \
  COSMERON_MACRO_INTERNAL_UNWRAP_MEMBER(                                       \
      COSMERON_MACRO_INTERNAL_OBJECT_GEN_PROTO_I, CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJECT_GEN_PROTO_TAG_3(CLASS, M)               \
  COSMERON_MACRO_INTERNAL_UNWRAP_MEMBER(                                       \
      COSMERON_MACRO_INTERNAL_OBJECT_GEN_PROTO_I, CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJECT_GEN_PROTO_TAG_4(CLASS, M)               \
  COSMERON_MACRO_INTERNAL_UNWRAP_MEMBER(                                       \
      COSMERON_MACRO_INTERNAL_OBJECT_GEN_PROTO_I, CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJECT_GEN_PROTO_TAG_5(CLASS, M)               \
  COSMERON_MACRO_INTERNAL_UNWRAP_MEMBER(                                       \
      COSMERON_MACRO_INTERNAL_OBJECT_GEN_PROTO_I, CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJECT_GEN_PROTO_TAG_107(CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJECT_GEN_PROTO_TAG_108(CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJECT_GEN_PROTO_TAG_109(CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJECT_GEN_PROTO_TAG_110(CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJECT_GEN_PROTO_TAG_111(CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJECT_GEN_PROTO_TAG_112(CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJECT_GEN_PROTO_TAG_113(CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJECT_GEN_PROTO_TAG_114(CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJECT_GEN_PROTO_TAG_115(CLASS, M)             \
  PP_FOREACH_D2_CTX(COSMERON_INTERNAL_SCOPE_CALLABLE_MEMBER, CLASS,            \
                    PP_UNWRAP PP_SEQ_GET_2 M)
#define COSMERON_MACRO_INTERNAL_OBJECT_GEN_PROTO_TAG_116(CLASS, M)             \
  PP_FOREACH_D2_CTX(COSMERON_INTERNAL_SCOPE_DELEGATE_MEMBER, CLASS,            \
                    PP_UNWRAP PP_SEQ_GET_2 M)
#define COSMERON_MACRO_INTERNAL_OBJECT_GEN_PROTO_TAG_117(CLASS, M)

#define COSMERON_MACRO_INTERNAL_OBJECT_GEN_PROTO_NORM(CLASS, M)                \
  PP_OP_CAT2(COSMERON_MACRO_INTERNAL_OBJECT_GEN_PROTO_TAG_, PP_SEQ_GET_1 M)(CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJECT_GEN_PROTO(CLASS, M)                     \
  COSMERON_MACRO_INTERNAL_OBJECT_GEN_PROTO_NORM(                               \
      CLASS, COSMERON_INTERNAL_NORM(M))

/* --- Event Fields in Struct --- */
#define COSMERON_MACRO_INTERNAL_OBJ_EVENT_FIELD_C_0(CLASS, I, N)
#define COSMERON_MACRO_INTERNAL_OBJ_EVENT_FIELD_C_1(CLASS, I, N)
#define COSMERON_MACRO_INTERNAL_OBJ_EVENT_FIELD_C_2(CLASS, I, N)
#define COSMERON_MACRO_INTERNAL_OBJ_EVENT_FIELD_C_3(CLASS, I, N)               \
  _Static_assert((I) <= 16, "Cosmeron Event capacity cannot exceed 16 slots"); \
  struct {                                                                     \
    uint8_t count;                                                             \
    COSMERON_TDELEGATE(NS(CLASS, N))                                           \
    listeners[COSMERON_EVENT_NORMALIZE_CAPACITY(I)];                           \
  } NS(event, N);
#define COSMERON_MACRO_INTERNAL_OBJ_EVENT_FIELD_C_4(CLASS, I, N)               \
  COSMERON_MACRO_INTERNAL_OBJ_EVENT_FIELD_C_3(CLASS, I, N)

#define COSMERON_MACRO_INTERNAL_OBJ_EVENT_FIELD_C_5(CLASS, I, N)

#define COSMERON_MACRO_INTERNAL_OBJ_EVENT_FIELD_I(CLASS, C, I, R, N, P, ...)   \
  PP_OP_CAT2(COSMERON_MACRO_INTERNAL_OBJ_EVENT_FIELD_C_, C)(CLASS, I, N)

#define COSMERON_MACRO_INTERNAL_OBJ_EVENT_FIELD_TAG_0(CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJ_EVENT_FIELD_TAG_1(CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJ_EVENT_FIELD_TAG_3(CLASS, M)                 \
  COSMERON_MACRO_INTERNAL_UNWRAP_MEMBER(                                       \
      COSMERON_MACRO_INTERNAL_OBJ_EVENT_FIELD_I, CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJ_EVENT_FIELD_TAG_4(CLASS, M)                 \
  COSMERON_MACRO_INTERNAL_UNWRAP_MEMBER(                                       \
      COSMERON_MACRO_INTERNAL_OBJ_EVENT_FIELD_I, CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJ_EVENT_FIELD_TAG_5(CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJ_EVENT_FIELD_TAG_107(CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJ_EVENT_FIELD_TAG_108(CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJ_EVENT_FIELD_TAG_109(CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJ_EVENT_FIELD_TAG_110(CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJ_EVENT_FIELD_TAG_111(CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJ_EVENT_FIELD_TAG_112(CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJ_EVENT_FIELD_TAG_113(CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJ_EVENT_FIELD_TAG_114(CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJ_EVENT_FIELD_TAG_115(CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJ_EVENT_FIELD_TAG_116(CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJ_EVENT_FIELD_TAG_117(CLASS, M)

#define COSMERON_MACRO_INTERNAL_OBJECT_GEN_EVENT_FIELD_NORM(CLASS, M)          \
  PP_OP_CAT2(COSMERON_MACRO_INTERNAL_OBJ_EVENT_FIELD_TAG_, PP_SEQ_GET_1 M)(    \
      CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJECT_GEN_EVENT_FIELD(CLASS, M)               \
  COSMERON_MACRO_INTERNAL_OBJECT_GEN_EVENT_FIELD_NORM(                         \
      CLASS, COSMERON_INTERNAL_NORM(M))

/* --- Event Initializer in Init --- */
#define COSMERON_MACRO_INTERNAL_OBJ_INIT_EVENT_C_0(CLASS, N)
#define COSMERON_MACRO_INTERNAL_OBJ_INIT_EVENT_C_1(CLASS, N)
#define COSMERON_MACRO_INTERNAL_OBJ_INIT_EVENT_C_2(CLASS, N)
#define COSMERON_MACRO_INTERNAL_OBJ_INIT_EVENT_C_3(CLASS, N)                   \
  self->NS(event, N).count = 0;
#define COSMERON_MACRO_INTERNAL_OBJ_INIT_EVENT_C_4(CLASS, N)                   \
  self->NS(event, N).count = 0;

#define COSMERON_MACRO_INTERNAL_OBJ_INIT_EVENT_C_5(CLASS, N)

#define COSMERON_MACRO_INTERNAL_OBJ_INIT_EVENT_I(CLASS, C, I, R, N, P, ...)    \
  PP_OP_CAT2(COSMERON_MACRO_INTERNAL_OBJ_INIT_EVENT_C_, C)(CLASS, N)

#define COSMERON_MACRO_INTERNAL_OBJ_INIT_EVENT_TAG_0(CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJ_INIT_EVENT_TAG_1(CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJ_INIT_EVENT_TAG_3(CLASS, M)                 \
  COSMERON_MACRO_INTERNAL_UNWRAP_MEMBER(                                       \
      COSMERON_MACRO_INTERNAL_OBJ_INIT_EVENT_I, CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJ_INIT_EVENT_TAG_4(CLASS, M)                 \
  COSMERON_MACRO_INTERNAL_UNWRAP_MEMBER(                                       \
      COSMERON_MACRO_INTERNAL_OBJ_INIT_EVENT_I, CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJ_INIT_EVENT_TAG_5(CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJ_INIT_EVENT_TAG_107(CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJ_INIT_EVENT_TAG_108(CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJ_INIT_EVENT_TAG_109(CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJ_INIT_EVENT_TAG_110(CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJ_INIT_EVENT_TAG_111(CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJ_INIT_EVENT_TAG_112(CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJ_INIT_EVENT_TAG_113(CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJ_INIT_EVENT_TAG_114(CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJ_INIT_EVENT_TAG_115(CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJ_INIT_EVENT_TAG_116(CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJ_INIT_EVENT_TAG_117(CLASS, M)

#define COSMERON_MACRO_INTERNAL_OBJECT_INIT_EVENT_NORM(CLASS, M)               \
  PP_OP_CAT2(COSMERON_MACRO_INTERNAL_OBJ_INIT_EVENT_TAG_, PP_SEQ_GET_1 M)(     \
      CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJECT_INIT_EVENT(CLASS, M)                    \
  COSMERON_MACRO_INTERNAL_OBJECT_INIT_EVENT_NORM(                              \
      CLASS, COSMERON_INTERNAL_NORM(M))

#define COSMERON_MACRO_INTERNAL_PROBE_CMP_CMPOUT ,
#define COSMERON_MACRO_INTERNAL_CMP_REST_I(a, b, ...) b
#define COSMERON_MACRO_INTERNAL_CMP_REST(...)                                  \
  COSMERON_MACRO_INTERNAL_CMP_REST_I(__VA_ARGS__, ~, ~)
#define COSMERON_MACRO_INTERNAL_IS_CMP_TYPE(r)                                 \
  PP_IS_EMPTY(COSMERON_MACRO_INTERNAL_CMP_REST(                                \
      PP_OP_CAT2(COSMERON_MACRO_INTERNAL_PROBE_CMP_, r)))

#define COSMERON_MACRO_INTERNAL_OBJ_CMP_ADAPTER_1(CLASS, N)                    \
  COSMERON_MACRO_INTERNAL_OBJ_CMP_ADAPTER_EX(CLASS, CLASS, N)

#define COSMERON_MACRO_INTERNAL_OBJ_CMP_ADAPTER_0(CLASS, N)

#define COSMERON_MACRO_INTERNAL_OBJ_EVENT_INLINE_PROC(CLASS, CAP, N, P, ARGS)  \
  COSMERON_MACRO_INTERNAL_OBJ_EVENT_INLINE_PROC_EX(CLASS, CLASS, CAP, N, P,    \
                                                   ARGS)

#define COSMERON_MACRO_INTERNAL_OBJ_EVENT_INLINE_OP(CLASS, CAP, N, P, ARGS)    \
  COSMERON_MACRO_INTERNAL_OBJ_EVENT_INLINE_OP_EX(CLASS, CLASS, CAP, N, P, ARGS)

#define COSMERON_MACRO_INTERNAL_OBJECT_INLINE_DEF_0(CLASS, C, R, N, P, ...)
#define COSMERON_MACRO_INTERNAL_OBJECT_INLINE_DEF_1(CLASS, C, R, N, P, ...)    \
  static inline COSMERON_MAYBE_UNUSED R NS(CLASS, N)                           \
      COSMERON_MACRO_INTERNAL_OBJ_EMIT_PARAMS(CLASS, C, P)                     \
          __VA_ARGS__ PP_OP_CAT2(COSMERON_MACRO_INTERNAL_OBJ_CMP_ADAPTER_,     \
                                 COSMERON_MACRO_INTERNAL_IS_CMP_TYPE(R))(      \
              CLASS, N)

#define COSMERON_MACRO_INTERNAL_OBJECT_GEN_INLINE_C_0(CLASS, I, R, N, P, ...)  \
  PP_OP_CAT2(COSMERON_MACRO_INTERNAL_OBJECT_INLINE_DEF_, I)(CLASS, 0, R, N, P, \
                                                            __VA_ARGS__)
#define COSMERON_MACRO_INTERNAL_OBJECT_GEN_INLINE_C_1(CLASS, I, R, N, P, ...)  \
  PP_OP_CAT2(COSMERON_MACRO_INTERNAL_OBJECT_INLINE_DEF_, I)(CLASS, 1, R, N, P, \
                                                            __VA_ARGS__)
#define COSMERON_MACRO_INTERNAL_OBJECT_GEN_INLINE_C_2(CLASS, I, R, N, P, ...)
#define COSMERON_MACRO_INTERNAL_OBJECT_GEN_INLINE_C_3(CLASS, I, R, N, P, ...)  \
  COSMERON_MACRO_INTERNAL_OBJ_EVENT_INLINE_PROC(CLASS, I, N, P, __VA_ARGS__)
#define COSMERON_MACRO_INTERNAL_OBJECT_GEN_INLINE_C_4(CLASS, I, R, N, P, ...)  \
  COSMERON_MACRO_INTERNAL_OBJ_EVENT_INLINE_OP(CLASS, I, N, P, __VA_ARGS__)
#define COSMERON_MACRO_INTERNAL_OBJECT_GEN_INLINE_C_5(CLASS, I, R, N, P, ...)  \
  COSMERON_MACRO_INTERNAL_CMP_EX_EMIT_DEF(CLASS, CLASS, I, N, __VA_ARGS__)     \
  COSMERON_MACRO_INTERNAL_OBJ_CMP_ADAPTER_EX(CLASS, CLASS, N)

#define COSMERON_MACRO_INTERNAL_OBJECT_GEN_INLINE_I(CLASS, C, I, R, N, P, ...) \
  PP_OP_CAT2(COSMERON_MACRO_INTERNAL_OBJECT_GEN_INLINE_C_, C)(CLASS, I, R, N,  \
                                                               P, __VA_ARGS__)

#define COSMERON_MACRO_INTERNAL_OBJ_GEN_INLINE_TAG_0(CLASS, M)                 \
  COSMERON_MACRO_INTERNAL_UNWRAP_MEMBER(                                       \
      COSMERON_MACRO_INTERNAL_OBJECT_GEN_INLINE_I, CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJ_GEN_INLINE_TAG_1(CLASS, M)                 \
  COSMERON_MACRO_INTERNAL_UNWRAP_MEMBER(                                       \
      COSMERON_MACRO_INTERNAL_OBJECT_GEN_INLINE_I, CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJ_GEN_INLINE_TAG_3(CLASS, M)                 \
  COSMERON_MACRO_INTERNAL_UNWRAP_MEMBER(                                       \
      COSMERON_MACRO_INTERNAL_OBJECT_GEN_INLINE_I, CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJ_GEN_INLINE_TAG_4(CLASS, M)                 \
  COSMERON_MACRO_INTERNAL_UNWRAP_MEMBER(                                       \
      COSMERON_MACRO_INTERNAL_OBJECT_GEN_INLINE_I, CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJ_GEN_INLINE_TAG_5(CLASS, M)                 \
  COSMERON_MACRO_INTERNAL_UNWRAP_MEMBER(                                       \
      COSMERON_MACRO_INTERNAL_OBJECT_GEN_INLINE_I, CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJ_GEN_INLINE_TAG_107(CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJ_GEN_INLINE_TAG_108(CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJ_GEN_INLINE_TAG_109(CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJ_GEN_INLINE_TAG_110(CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJ_GEN_INLINE_TAG_111(CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJ_GEN_INLINE_TAG_112(CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJ_GEN_INLINE_TAG_113(CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJ_GEN_INLINE_TAG_114(CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJ_GEN_INLINE_TAG_115(CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJ_GEN_INLINE_TAG_116(CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJ_GEN_INLINE_TAG_117(CLASS, M)

#define COSMERON_MACRO_INTERNAL_OBJECT_GEN_INLINE_NORM(CLASS, M)               \
  PP_OP_CAT2(COSMERON_MACRO_INTERNAL_OBJ_GEN_INLINE_TAG_, PP_SEQ_GET_1 M)(CLASS, M)
#define COSMERON_MACRO_INTERNAL_OBJECT_GEN_INLINE(CLASS, M)                    \
  COSMERON_MACRO_INTERNAL_OBJECT_GEN_INLINE_NORM(                              \
      CLASS, COSMERON_INTERNAL_NORM(M))

/* ------------------------------------------------------------
 * 3. Top-Level OBJECT Declarator
 * ------------------------------------------------------------ */

#define COSMERON_INTERNAL_OBJECT_DEF_WITH_FT(CLASS, FIELDS_BLOCK, ...)         \
  typedef struct CLASS CLASS;                                                  \
  typedef struct NS(CLASS, FunctionTable) NS(CLASS, FunctionTable);            \
  PP_FOREACH_CTX(COSMERON_MACRO_INTERNAL_OBJECT_GEN_PROTO, CLASS, __VA_ARGS__) \
  struct NS(CLASS, FunctionTable) {                                            \
    int _reserved;                                                             \
    PP_FOREACH_CTX(COSMERON_MACRO_INTERNAL_OBJ_FT_FIELD, CLASS, __VA_ARGS__)   \
  };                                                                           \
  struct CLASS {                                                               \
    const struct NS(CLASS, FunctionTable) * api;                               \
    COSMERON_INTERNAL_UNWRAP_FIELDS(FIELDS_BLOCK)                              \
    PP_FOREACH_CTX(COSMERON_MACRO_INTERNAL_OBJECT_GEN_EVENT_FIELD, CLASS,      \
                   __VA_ARGS__)                                                \
  };                                                                           \
  PP_FOREACH_CTX(COSMERON_MACRO_INTERNAL_OBJECT_GEN_INLINE, CLASS,             \
                 __VA_ARGS__)                                                  \
  static inline const struct NS(CLASS, FunctionTable) *                        \
      NS(CLASS, GetFunctionTable)(void) {                                      \
    static const struct NS(CLASS, FunctionTable)                               \
        table = {._reserved = 0,                                               \
                 PP_FOREACH_CTX(COSMERON_MACRO_INTERNAL_OBJ_FT_ENTRY, CLASS,   \
                                __VA_ARGS__)};                                 \
    return &table;                                                             \
  }                                                                            \
  static inline OPSTATUS NS(CLASS, Init)(CLASS * self) {                       \
    if (!self)                                                                 \
      return COSMERON_STATUS_CONST(INVALID_ARGUMENT);                          \
    self->api = NS(CLASS, GetFunctionTable)();                                 \
    PP_FOREACH_CTX(COSMERON_MACRO_INTERNAL_OBJECT_INIT_EVENT, CLASS,           \
                   __VA_ARGS__)                                                \
    return COSMERON_STATUS_CONST(SUCCESS);                                     \
  }                                                                            \
  typedef int NS(_cosmeron_object_semi, CLASS, __LINE__)

#define COSMERON_INTERNAL_OBJECT_DEF_NO_FT(CLASS, FIELDS_BLOCK, ...)           \
  typedef struct CLASS CLASS;                                                  \
  PP_FOREACH_CTX(COSMERON_MACRO_INTERNAL_OBJECT_GEN_PROTO, CLASS, __VA_ARGS__) \
  struct CLASS {                                                               \
    COSMERON_INTERNAL_UNWRAP_FIELDS(FIELDS_BLOCK)                              \
    PP_FOREACH_CTX(COSMERON_MACRO_INTERNAL_OBJECT_GEN_EVENT_FIELD, CLASS,      \
                   __VA_ARGS__)                                                \
  };                                                                           \
  PP_FOREACH_CTX(COSMERON_MACRO_INTERNAL_OBJECT_GEN_INLINE, CLASS,             \
                 __VA_ARGS__)                                                  \
  static inline OPSTATUS NS(CLASS, Init)(CLASS * self) {                       \
    if (!self)                                                                 \
      return COSMERON_STATUS_CONST(INVALID_ARGUMENT);                          \
    PP_FOREACH_CTX(COSMERON_MACRO_INTERNAL_OBJECT_INIT_EVENT, CLASS,           \
                   __VA_ARGS__)                                                \
    return COSMERON_STATUS_CONST(SUCCESS);                                     \
  }                                                                            \
  typedef int NS(_cosmeron_object_semi, CLASS, __LINE__)

#define COSMERON_OBJECT_DEF(CLASS, FIELDS_BLOCK, ...)                          \
  PP_IIF(COSMERON_INTERNAL_STANDALONE_OBJ_FT_DISABLED(CLASS, (__VA_ARGS__)),   \
         COSMERON_INTERNAL_OBJECT_DEF_NO_FT,                                   \
         COSMERON_INTERNAL_OBJECT_DEF_WITH_FT)(CLASS, FIELDS_BLOCK, __VA_ARGS__)

#ifdef COSMERON_SHORT_MACROS
#define OBJECT_DEF(CLASS, FIELDS_BLOCK, ...)                                   \
  COSMERON_OBJECT_DEF(CLASS, FIELDS_BLOCK, __VA_ARGS__)
#endif

#ifdef COSMERON_SHORT_MACROS
#define OBJECT(CLASS, FIELDS_BLOCK, ...)                                       \
  COSMERON_OBJECT_DEF(CLASS, FIELDS_BLOCK, __VA_ARGS__)
#endif

#define COSMERON_INTERNAL_OBJECT_EXTENDS_WITH_FT(CLASS, BASE_CLASS,            \
                                                 FIELDS_BLOCK, ...)            \
  typedef struct CLASS CLASS;                                                  \
  typedef struct NS(CLASS, FunctionTable) NS(CLASS, FunctionTable);            \
  PP_FOREACH_CTX(COSMERON_MACRO_INTERNAL_OBJECT_GEN_PROTO, CLASS, __VA_ARGS__) \
  struct NS(CLASS, FunctionTable) {                                            \
    int _reserved;                                                             \
    PP_FOREACH_CTX(COSMERON_MACRO_INTERNAL_OBJ_FT_FIELD, CLASS, __VA_ARGS__)   \
  };                                                                           \
  struct CLASS {                                                               \
    BASE_CLASS base;                                                           \
    const struct NS(CLASS, FunctionTable) * api;                               \
    COSMERON_INTERNAL_UNWRAP_FIELDS(FIELDS_BLOCK)                              \
    PP_FOREACH_CTX(COSMERON_MACRO_INTERNAL_OBJECT_GEN_EVENT_FIELD, CLASS,      \
                   __VA_ARGS__)                                                \
  };                                                                           \
  PP_FOREACH_CTX(COSMERON_MACRO_INTERNAL_OBJECT_GEN_INLINE, CLASS,             \
                 __VA_ARGS__)                                                  \
  static inline COSMERON_MAYBE_UNUSED const struct NS(CLASS, FunctionTable) *  \
      NS(CLASS, GetFunctionTable)(void) {                                      \
    static const struct NS(CLASS, FunctionTable)                               \
        table = {._reserved = 0,                                               \
                 PP_FOREACH_CTX(COSMERON_MACRO_INTERNAL_OBJ_FT_ENTRY, CLASS,   \
                                __VA_ARGS__)};                                 \
    return &table;                                                             \
  }                                                                            \
  static inline COSMERON_MAYBE_UNUSED OPSTATUS NS(CLASS, Init)(                \
      CLASS * self) {                                                          \
    if (!self)                                                                 \
      return COSMERON_STATUS_CONST(INVALID_ARGUMENT);                          \
    (void)NS(BASE_CLASS, Init)(&self->base);                                   \
    self->api = NS(CLASS, GetFunctionTable)();                                 \
    PP_FOREACH_CTX(COSMERON_MACRO_INTERNAL_OBJECT_INIT_EVENT, CLASS,           \
                   __VA_ARGS__)                                                \
    return COSMERON_STATUS_CONST(SUCCESS);                                     \
  }                                                                            \
  typedef int NS(_cosmeron_object_semi, CLASS, __LINE__)

#define COSMERON_INTERNAL_OBJECT_EXTENDS_NO_FT(CLASS, BASE_CLASS,              \
                                               FIELDS_BLOCK, ...)              \
  typedef struct CLASS CLASS;                                                  \
  PP_FOREACH_CTX(COSMERON_MACRO_INTERNAL_OBJECT_GEN_PROTO, CLASS, __VA_ARGS__) \
  struct CLASS {                                                               \
    BASE_CLASS base;                                                           \
    COSMERON_INTERNAL_UNWRAP_FIELDS(FIELDS_BLOCK)                              \
    PP_FOREACH_CTX(COSMERON_MACRO_INTERNAL_OBJECT_GEN_EVENT_FIELD, CLASS,      \
                   __VA_ARGS__)                                                \
  };                                                                           \
  PP_FOREACH_CTX(COSMERON_MACRO_INTERNAL_OBJECT_GEN_INLINE, CLASS,             \
                 __VA_ARGS__)                                                  \
  static inline COSMERON_MAYBE_UNUSED OPSTATUS NS(CLASS, Init)(                \
      CLASS * self) {                                                          \
    if (!self)                                                                 \
      return COSMERON_STATUS_CONST(INVALID_ARGUMENT);                          \
    (void)NS(BASE_CLASS, Init)(&self->base);                                   \
    PP_FOREACH_CTX(COSMERON_MACRO_INTERNAL_OBJECT_INIT_EVENT, CLASS,           \
                   __VA_ARGS__)                                                \
    return COSMERON_STATUS_CONST(SUCCESS);                                     \
  }                                                                            \
  typedef int NS(_cosmeron_object_semi, CLASS, __LINE__)

#define COSMERON_OBJECT_EXTENDS(CLASS, BASE_CLASS, FIELDS_BLOCK, ...)          \
  PP_IIF(COSMERON_INTERNAL_STANDALONE_OBJ_FT_DISABLED(CLASS, (__VA_ARGS__)),   \
         COSMERON_INTERNAL_OBJECT_EXTENDS_NO_FT,                               \
         COSMERON_INTERNAL_OBJECT_EXTENDS_WITH_FT)(CLASS, BASE_CLASS,          \
                                                   FIELDS_BLOCK, __VA_ARGS__)

#ifdef COSMERON_SHORT_MACROS
#define OBJECT_EXTENDS(CLASS, BASE_CLASS, FIELDS_BLOCK, ...)                   \
  COSMERON_OBJECT_EXTENDS(CLASS, BASE_CLASS, FIELDS_BLOCK, __VA_ARGS__)
#endif

/* ------------------------------------------------------------
 * 4. Legacy / Manual Form (Backwards Compatibility)
 * ------------------------------------------------------------ */

#if !defined(OBJECT_DISABLE_FUNCTION_TABLE) &&                                 \
    !defined(MODULE_DISABLE_FUNCTION_TABLE)

#define COSMERON_MACRO_INTERNAL_OBJECT_GEN_FT(CLASS, METHODS)                  \
  typedef struct NS(CLASS, FunctionTable) {                                    \
    METHODS(COSMERON_MACRO_INTERNAL_OBJECT_FT_FIELD, CLASS)                    \
  } NS(CLASS, FunctionTable);

#define COSMERON_MACRO_INTERNAL_OBJECT_FT_FIELD(METHOD_NAME, CLASS)            \
  COSMERON_TYPEOF(NS(CLASS, METHOD_NAME)) *METHOD_NAME;

#define COSMERON_MACRO_INTERNAL_OBJECT_API_FIELD(CLASS)                        \
  const struct NS(CLASS, FunctionTable) * api;

#define COSMERON_MACRO_INTERNAL_OBJECT_FT_ENTRY(METHOD_NAME, CLASS)            \
  .METHOD_NAME = NS(CLASS, METHOD_NAME),

#define COSMERON_MACRO_INTERNAL_OBJECT_GEN_INSTANCE(CLASS)                     \
  static const struct NS(CLASS, FunctionTable) NS(CLASS, functions) = {        \
      NS(CLASS, METHODS)(COSMERON_MACRO_INTERNAL_OBJECT_FT_ENTRY, CLASS)};

#define COSMERON_MACRO_INTERNAL_OBJECT_SET_API(CLASS, SELF)                    \
  (SELF)->api = &NS(CLASS, functions);

#else

#define COSMERON_MACRO_INTERNAL_OBJECT_GEN_FT(CLASS, METHODS)
#define COSMERON_MACRO_INTERNAL_OBJECT_API_FIELD(CLASS) char _unused;
#define COSMERON_MACRO_INTERNAL_OBJECT_GEN_INSTANCE(CLASS)
#define COSMERON_MACRO_INTERNAL_OBJECT_SET_API(CLASS, SELF)

#endif

#define COSMERON_MACRO_INTERNAL_OBJECT_DECL_PROTOS(CLASS, METHODS)             \
  METHODS(COSMERON_MACRO_INTERNAL_OBJECT_PROTO_DECL, CLASS)

#define COSMERON_MACRO_INTERNAL_OBJECT_PROTO_DECL(METHOD_NAME, CLASS)          \
  typedef void NS(CLASS, METHOD_NAME, ret_t);                                  \
  typedef CLASS NS(CLASS, METHOD_NAME, self_t);                                \
  struct NS(CLASS, METHOD_NAME, sig) {                                         \
    int _unused;                                                               \
  };                                                                           \
  NS(CLASS, METHOD_NAME, PROTOTYPE);

#define OBJECT_STRUCT(CLASS, ...)                                              \
  typedef struct CLASS CLASS;                                                  \
  COSMERON_MACRO_INTERNAL_OBJECT_DECL_PROTOS(CLASS, NS(CLASS, METHODS))        \
  COSMERON_MACRO_INTERNAL_OBJECT_GEN_FT(CLASS, NS(CLASS, METHODS))             \
  struct CLASS {                                                               \
    COSMERON_MACRO_INTERNAL_OBJECT_API_FIELD(CLASS)                            \
    __VA_ARGS__                                                                \
  };                                                                           \
  COSMERON_MACRO_INTERNAL_OBJECT_GEN_INSTANCE(CLASS)                           \
  static inline OPSTATUS NS(CLASS, Init)(CLASS * self) {                       \
    if (!self)                                                                 \
      return COSMERON_STATUS_CONST(INVALID_ARGUMENT);                          \
    COSMERON_MACRO_INTERNAL_OBJECT_SET_API(CLASS, self)                        \
    return COSMERON_STATUS_CONST(SUCCESS);                                     \
  }                                                                            \
  typedef int NS(_cosmeron_object_struct_semi, CLASS, __LINE__)

/* ------------------------------------------------------------
 * 5. Object Implementation Finalizer
 * ------------------------------------------------------------ */

#define COSMERON_OBJECT_IMPLEMENT(CLASS)                                       \
  typedef int NS(_cosmeron_object_implemented, CLASS, __LINE__)

#define COSMERON_OBJECT_IMPLEMENT_INLINE(CLASS)                                \
  COSMERON_OBJECT_IMPLEMENT(CLASS)

#define OBJECT_IMPLEMENT(CLASS) COSMERON_OBJECT_IMPLEMENT(CLASS)
#define OBJECT_IMPLEMENT_INLINE(CLASS) COSMERON_OBJECT_IMPLEMENT_INLINE(CLASS)

/* EOF */
