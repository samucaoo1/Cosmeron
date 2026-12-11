#pragma once

#include "../Shared/Dynamic.inc"
#include <objc/message.h>
#include <objc/runtime.h>

/* ========================================================================== */
/* iOS Native Backend (Zero-Link GCController via ObjC Runtime + Host Bridge) */
/* ========================================================================== */

typedef struct MODULE_ITYPE(Input, IOSBackend) {
  void *gameControllerFramework;
  id activeControllers[MODULE_CONST(Input, Limit, DEVICE_CAPACITY)];
  bool started;
} MODULE_ITYPE(Input, IOSBackend);

static inline MODULE_ENUM(Input, BackendKind) MODULE_IFUNC(
    Input, Backend, Kind)(void) {
  return MODULE_CONST(Input, BackendKind, IOS);
}

static inline void MODULE_IFUNC(Input, Backend, Destroy)(
    MODULE_ITYPE(Input, BackendSink) *sink, void **backendState) {
  (void)sink;
  if (backendState == NULL || *backendState == NULL) {
    return;
  }
  MODULE_ITYPE(Input, IOSBackend) *s =
      (MODULE_ITYPE(Input, IOSBackend) *)*backendState;
  if (s->gameControllerFramework != NULL) {
    (void)dlclose(s->gameControllerFramework);
  }
  (void)MODULE_CALL(Memory, Alloc, Free, (backendState));
}

static inline OPSTATUS MODULE_IFUNC(Input, Backend, Update)(
    MODULE_ITYPE(Input, BackendSink) *sink, void **backendState) {
  if (*backendState == NULL) {
    OPSTATUS allocStatus = MODULE_CALL(
        Memory, Alloc, ZeroBytes,
        (backendState, sizeof(MODULE_ITYPE(Input, IOSBackend))));
    if (allocStatus != STATUS_CONST(SUCCESS)) {
      return allocStatus;
    }
  }
  MODULE_ITYPE(Input, IOSBackend) *s =
      (MODULE_ITYPE(Input, IOSBackend) *)*backendState;
  if (!s->started) {
    s->gameControllerFramework = dlopen(
        "/System/Library/Frameworks/GameController.framework/GameController",
        RTLD_LOCAL | RTLD_LAZY);
    s->started = true;
  }
  if (s->gameControllerFramework == NULL) {
    return STATUS_CONST(NOT_AVAILABLE);
  }
  Class gcClass = objc_getClass("GCController");
  if (gcClass == Nil) {
    return STATUS_CONST(NOT_AVAILABLE);
  }
  typedef id (*Send0Fn)(id, SEL);
  typedef NSUInteger (*SendCountFn)(id, SEL);
  typedef id (*SendIndexFn)(id, SEL, NSUInteger);
  Send0Fn send0 = (Send0Fn)objc_msgSend;
  SendCountFn sendCount = (SendCountFn)objc_msgSend;
  SendIndexFn sendIndex = (SendIndexFn)objc_msgSend;

  id array = send0((id)gcClass, sel_registerName("controllers"));
  if (array == nil) {
    return STATUS_CONST(NOT_AVAILABLE);
  }
  NSUInteger count = sendCount(array, sel_registerName("count"));
  bool available = false;
  for (size_t slot = 0U; slot < sink->deviceCapacity; ++slot) {
    id found = (slot < (size_t)count)
                   ? sendIndex(array, sel_registerName("objectAtIndex:"),
                               (NSUInteger)slot)
                   : nil;
    if (found == nil) {
      if (s->activeControllers[slot] != nil) {
        s->activeControllers[slot] = nil;
        MODULE_IFUNC(Input, SinkDisconnectController)(sink, slot);
      }
      continue;
    }
    available = true;
    *sink->capabilities |= MODULE_CONST(Input, Capability, CONTROLLERS);
    if (s->activeControllers[slot] != found) {
      if (s->activeControllers[slot] != nil) {
        MODULE_IFUNC(Input, SinkDisconnectController)(sink, slot);
      }
      s->activeControllers[slot] = found;
      MODULE_TYPE(Input, Controller) *ctrl =
          MODULE_IFUNC(Input, SinkConnectController)(sink, slot,
                                                     "iOS GCController");
      if (ctrl != NULL) {
        ctrl->buttonCount = MODULE_CONST(Input, GamepadButton, COUNT);
        ctrl->axisCount = MODULE_CONST(Input, GamepadAxis, COUNT);
        sink->gamepads[slot].mapped = true;
        sink->gamepads[slot].standardProvided = true;
      }
    }
  }
  return available ? STATUS_CONST(SUCCESS) : STATUS_CONST(NOT_AVAILABLE);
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
