#pragma once

#include "../Shared/Dynamic.inc"

/* ========================================================================== */
/* iOS Native Backend (Zero-Link GCController via dlopen + ObjC Runtime)      */
/* ========================================================================== */

typedef void *MODULE_ITYPE(Input, ObjCId);
typedef void *MODULE_ITYPE(Input, ObjCSel);

typedef struct MODULE_ITYPE(Input, IOSBackend) {
  void *objcLibrary;
  void *gameControllerFramework;
  MODULE_ITYPE(Input, ObjCId)(*getClass)(const char *);
  MODULE_ITYPE(Input, ObjCSel)(*selRegister)(const char *);
  MODULE_ITYPE(Input, ObjCId)(*msgSend0)(MODULE_ITYPE(Input, ObjCId),
                                         MODULE_ITYPE(Input, ObjCSel));
  unsigned long (*msgSendCount)(MODULE_ITYPE(Input, ObjCId),
                                MODULE_ITYPE(Input, ObjCSel));
  MODULE_ITYPE(Input, ObjCId)(*msgSendIndex)(MODULE_ITYPE(Input, ObjCId),
                                             MODULE_ITYPE(Input, ObjCSel),
                                             unsigned long);
  MODULE_ITYPE(Input, ObjCId)
      activeControllers[MODULE_CONST(Input, Limit, DEVICE_CAPACITY)];
  bool started;
  bool ready;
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
  if (s->objcLibrary != NULL) {
    (void)dlclose(s->objcLibrary);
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
    s->started = true;
    s->objcLibrary = dlopen("/usr/lib/libobjc.A.dylib", RTLD_LOCAL | RTLD_LAZY);
    s->gameControllerFramework = dlopen(
        "/System/Library/Frameworks/GameController.framework/GameController",
        RTLD_LOCAL | RTLD_LAZY);
    if (s->objcLibrary != NULL && s->gameControllerFramework != NULL) {
      COSMERON_MACRO_INTERNAL_INPUT_DLSYM(s->objcLibrary, s->getClass,
                                          "objc_getClass");
      COSMERON_MACRO_INTERNAL_INPUT_DLSYM(s->objcLibrary, s->selRegister,
                                          "sel_registerName");
      COSMERON_MACRO_INTERNAL_INPUT_DLSYM(s->objcLibrary, s->msgSend0,
                                          "objc_msgSend");
      COSMERON_MACRO_INTERNAL_INPUT_DLSYM(s->objcLibrary, s->msgSendCount,
                                          "objc_msgSend");
      COSMERON_MACRO_INTERNAL_INPUT_DLSYM(s->objcLibrary, s->msgSendIndex,
                                          "objc_msgSend");
      if (s->getClass != NULL && s->selRegister != NULL &&
          s->msgSend0 != NULL && s->msgSendCount != NULL &&
          s->msgSendIndex != NULL) {
        s->ready = true;
      }
    }
  }
  if (!s->ready) {
    return STATUS_CONST(NOT_AVAILABLE);
  }

  MODULE_ITYPE(Input, ObjCId) gcClass = s->getClass("GCController");
  if (gcClass == NULL) {
    return STATUS_CONST(NOT_AVAILABLE);
  }
  MODULE_ITYPE(Input, ObjCId) array =
      s->msgSend0(gcClass, s->selRegister("controllers"));
  if (array == NULL) {
    return STATUS_CONST(NOT_AVAILABLE);
  }
  unsigned long count = s->msgSendCount(array, s->selRegister("count"));
  MODULE_ITYPE(Input, ObjCSel) objectAtIndexSel =
      s->selRegister("objectAtIndex:");
  bool available = false;
  for (size_t slot = 0U; slot < sink->deviceCapacity; ++slot) {
    MODULE_ITYPE(Input, ObjCId) found =
        (slot < (size_t)count)
            ? s->msgSendIndex(array, objectAtIndexSel, (unsigned long)slot)
            : NULL;
    if (found == NULL) {
      if (s->activeControllers[slot] != NULL) {
        s->activeControllers[slot] = NULL;
        MODULE_IFUNC(Input, SinkDisconnectController)(sink, slot);
      }
      continue;
    }
    available = true;
    *sink->capabilities |= MODULE_CONST(Input, Capability, CONTROLLERS);
    if (s->activeControllers[slot] != found) {
      if (s->activeControllers[slot] != NULL) {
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
