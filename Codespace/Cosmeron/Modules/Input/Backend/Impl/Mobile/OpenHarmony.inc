#pragma once

/* ========================================================================== */
/* OpenHarmony Native Host / Application Backend                              */
/* ========================================================================== */

static inline MODULE_ENUM(Input, BackendKind) MODULE_IFUNC(
    Input, Backend, Kind)(void) {
  return MODULE_CONST(Input, BackendKind, OPENHARMONY);
}

static inline void MODULE_IFUNC(Input, Backend, Destroy)(
    MODULE_ITYPE(Input, BackendSink) *sink, void **backendState) {
  (void)sink;
  (void)backendState;
}

static inline OPSTATUS MODULE_IFUNC(Input, Backend, Update)(
    MODULE_ITYPE(Input, BackendSink) *sink, void **backendState) {
  (void)sink;
  (void)backendState;
  return STATUS_CONST(SUCCESS);
}

static inline OPSTATUS MODULE_IFUNC(Input, Backend, Rumble)(
    MODULE_ITYPE(Input, BackendSink) *sink, void *backendState, size_t slot,
    float low, float high, uint32_t ms) {
  (void)sink;
  (void)backendState;
  (void)slot;
  (void)low;
  (void)high;
  (void)ms;
  return STATUS_CONST(NOT_SUPPORTED);
}

/* EOF */
