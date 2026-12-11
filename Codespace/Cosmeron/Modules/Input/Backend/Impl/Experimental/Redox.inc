#pragma once

#include <errno.h>
#include <fcntl.h>
#include <unistd.h>

/* ========================================================================== */
/* Redox OS Native Non-Blocking Input Scheme Backend                          */
/* ========================================================================== */

typedef struct MODULE_ITYPE(Input, RedoxBackend) {
  int fd;
  bool triedOpen;
} MODULE_ITYPE(Input, RedoxBackend);

static inline MODULE_ENUM(Input, BackendKind) MODULE_IFUNC(
    Input, Backend, Kind)(void) {
  return MODULE_CONST(Input, BackendKind, REDOX);
}

static inline void MODULE_IFUNC(Input, Backend, Destroy)(
    MODULE_ITYPE(Input, BackendSink) *sink, void **backendState) {
  (void)sink;
  if (backendState == NULL || *backendState == NULL) {
    return;
  }
  MODULE_ITYPE(Input, RedoxBackend) *s =
      (MODULE_ITYPE(Input, RedoxBackend) *)*backendState;
  if (s->fd >= 0) {
    close(s->fd);
    s->fd = -1;
  }
  (void)MODULE_CALL(Memory, Alloc, Free, (backendState));
}

static inline OPSTATUS MODULE_IFUNC(Input, Backend, Update)(
    MODULE_ITYPE(Input, BackendSink) *sink, void **backendState) {
  if (*backendState == NULL) {
    OPSTATUS allocStatus = MODULE_CALL(
        Memory, Alloc, ZeroBytes,
        (backendState, sizeof(MODULE_ITYPE(Input, RedoxBackend))));
    if (allocStatus != STATUS_CONST(SUCCESS)) {
      return allocStatus;
    }
    ((MODULE_ITYPE(Input, RedoxBackend) *)*backendState)->fd = -1;
  }
  MODULE_ITYPE(Input, RedoxBackend) *s =
      (MODULE_ITYPE(Input, RedoxBackend) *)*backendState;
  if (sink->captureMode == MODULE_CONST(Input, CaptureMode, APPLICATION)) {
    return STATUS_CONST(SUCCESS);
  }
  if (!s->triedOpen) {
    s->triedOpen = true;
    s->fd = open("/scheme/input/events", O_RDONLY | O_NONBLOCK);
  }
  if (s->fd < 0) {
    return STATUS_CONST(NOT_AVAILABLE);
  }
  /* Drain raw Redox input events if available */
  uint8_t buf[64];
  ssize_t n = read(s->fd, buf, sizeof(buf));
  if (n < 0 && errno != EAGAIN && errno != EWOULDBLOCK) {
    close(s->fd);
    s->fd = -1;
    return STATUS_CONST(NOT_AVAILABLE);
  }
  *sink->capabilities |= MODULE_CONST(Input, Capability, KEYBOARD) |
                         MODULE_CONST(Input, Capability, MOUSE_BUTTONS);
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
