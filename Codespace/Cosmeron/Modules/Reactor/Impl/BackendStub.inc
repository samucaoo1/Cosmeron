#pragma once

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Reactor,
    ISTRUCT(BackendState,
        FIELDS(
            bool woken;
        )
    )
));

static MODULE_ENUM(Reactor, BackendKind) NS(Reactor, Backend, Internal, Kind)(
    void) {
  return CNS(Reactor, BackendKind, STUB);
}

static intptr_t NS(Reactor, Backend, Internal, GetWakeHandle)(
    const MODULE_ITYPE(Reactor, BackendState) *b) {
  (void)b;
  return 0;
}

static OPSTATUS NS(Reactor, Backend, Internal, Init)(
    MODULE_ITYPE(Reactor, BackendState) *b) {
  b->woken = false;
  return STATUS_CONST(SUCCESS);
}

static void NS(Reactor, Backend, Internal, Destroy)(
    MODULE_ITYPE(Reactor, BackendState) *b) {
  b->woken = false;
}

static OPSTATUS NS(Reactor, Backend, Internal, Add)(
    MODULE_ITYPE(Reactor, BackendState) *b,
    intptr_t handle, uint64_t token, uint32_t interests) {
  (void)b; (void)handle; (void)token; (void)interests;
  return STATUS_CONST(SUCCESS);
}

static OPSTATUS NS(Reactor, Backend, Internal, Modify)(
    MODULE_ITYPE(Reactor, BackendState) *b,
    intptr_t handle, uint64_t token, uint32_t interests) {
  (void)b; (void)handle; (void)token; (void)interests;
  return STATUS_CONST(SUCCESS);
}

static OPSTATUS NS(Reactor, Backend, Internal, Remove)(
    MODULE_ITYPE(Reactor, BackendState) *b, intptr_t handle) {
  (void)b; (void)handle;
  return STATUS_CONST(SUCCESS);
}

static OPSTATUS NS(Reactor, Backend, Internal, Wake)(
    const MODULE_TYPE(Reactor, Waker) *waker) {
  (void)waker;
  return STATUS_CONST(SUCCESS);
}

static void NS(Reactor, Backend, Internal, DrainWake)(
    MODULE_ITYPE(Reactor, BackendState) *b) {
  b->woken = false;
}

static OPSTATUS NS(Reactor, Backend, Internal, Wait)(
    MODULE_ITYPE(Reactor, BackendState) *b,
    const MODULE_ITYPE(Reactor, IOSlot) *slots, size_t slotCount,
    int32_t timeoutMs,
    MODULE_ITYPE(Reactor, BackendReady) *outReady, size_t maxReady,
    size_t *outCount) {
  (void)b; (void)slots; (void)slotCount; (void)outReady; (void)maxReady;
  if (timeoutMs > 0) {
    MODULE_TYPE(Chrono, Span) span;
    span.nanoseconds = (int64_t)timeoutMs *
                       (int64_t)CNS(Reactor, Internal, NS_PER_MS);
    (void)MODULE_FUNC(Chrono, Clock, Sleep)(span);
  }
  *outCount = 0U;
  return STATUS_CONST(SUCCESS);
}

/* EOF */
