#pragma once

#if OS_FREEBSD
#include <dev/evdev/input.h>
#else
#include <linux/input.h>
#endif

#include "../Shared/X11.inc"
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

/* ========================================================================== */
/* Linux / FreeBSD evdev Backend (Context-Owned, Zero Globals)                */
/* ========================================================================== */

#define COSMERON_MACRO_INTERNAL_INPUT_LINUX_PATH_CAPACITY 256U
#define COSMERON_MACRO_INTERNAL_INPUT_LINUX_EFFECT_NONE (-1)
#define COSMERON_MACRO_INTERNAL_INPUT_LINUX_READ_BUDGET 4096U

typedef struct MODULE_ITYPE(Input, LinuxDevice) {
  int fd;
  int effect;
  bool used;
  bool writable;
  bool controller;
  bool dropped;
  bool keyboard;
  bool mouse;
  bool preciseX;
  bool preciseY;
  dev_t deviceNumber;
  ino_t inode;
  char path[COSMERON_MACRO_INTERNAL_INPUT_LINUX_PATH_CAPACITY];
  unsigned char keys[(KEY_CNT + CHAR_BIT - 1) / CHAR_BIT];
  int buttonMap[KEY_CNT];
  int axisMap[ABS_CNT];
  struct input_absinfo abs[ABS_CNT];
  int hatX[MODULE_CONST(Input, Limit, MAX_HATS)];
  int hatY[MODULE_CONST(Input, Limit, MAX_HATS)];
} MODULE_ITYPE(Input, LinuxDevice);

typedef struct MODULE_ITYPE(Input, LinuxBackend) {
  MODULE_ITYPE(Input, LinuxDevice)
      devices[MODULE_CONST(Input, Limit, DEVICE_CAPACITY)];
  MODULE_ITYPE(Input, XState) x11;
  time_t scanTime;
} MODULE_ITYPE(Input, LinuxBackend);

static inline int MODULE_IFUNC(Input, EvdevIoctl)(int fd, unsigned long request,
                                                  void *result) {
#if OS_LINUX && !LIBC_GLIBC
  return ioctl(fd, (int)request, result);
#else
  return ioctl(fd, request, result);
#endif
}

static inline bool MODULE_IFUNC(Input, LinuxBit)(const unsigned char *bits,
                                                 unsigned index) {
  return (bits[index / CHAR_BIT] & (1U << (index % CHAR_BIT))) != 0U;
}

static inline void MODULE_IFUNC(Input, LinuxSetBit)(unsigned char *bits,
                                                    unsigned index, bool down) {
  unsigned char mask = (unsigned char)(1U << (index % CHAR_BIT));
  if (down) {
    bits[index / CHAR_BIT] |= mask;
  } else {
    bits[index / CHAR_BIT] &= (unsigned char)~mask;
  }
}

static inline MODULE_ENUM(Input, Key) MODULE_IFUNC(Input, LinuxKey)(
    unsigned code) {
  switch (code) {
#define COSMERON_MACRO_INTERNAL_INPUT_LINUX_KEY_EMIT(NAME, LINUX_CODE)         \
  case LINUX_CODE:                                                             \
    return MODULE_CONST(Input, Key, NAME);
#define COSMERON_MACRO_INTERNAL_INPUT_LINUX_KEY_CASE(ROW)                      \
  COSMERON_MACRO_INTERNAL_INPUT_LINUX_KEY_EMIT(INPUT_KEY_GET(NAME, ROW),       \
                                               INPUT_KEY_GET(LINUX, ROW))
    INPUT_KEY_TABLE(COSMERON_MACRO_INTERNAL_INPUT_LINUX_KEY_CASE)
#undef COSMERON_MACRO_INTERNAL_INPUT_LINUX_KEY_CASE
#undef COSMERON_MACRO_INTERNAL_INPUT_LINUX_KEY_EMIT
  default:
    return MODULE_CONST(Input, Key, UNKNOWN);
  }
}

static inline bool MODULE_IFUNC(Input, LinuxHeld)(
    const MODULE_ITYPE(Input, LinuxBackend) *backend, unsigned code) {
  for (size_t i = 0U; i < MODULE_CONST(Input, Limit, DEVICE_CAPACITY); ++i) {
    const MODULE_ITYPE(Input, LinuxDevice) *n = &backend->devices[i];
    if (n->used && !n->controller &&
        MODULE_IFUNC(Input, LinuxBit)(n->keys, code)) {
      return true;
    }
  }
  return false;
}

static inline void MODULE_IFUNC(Input, LinuxAggregate)(
    MODULE_ITYPE(Input, BackendSink) *sink,
    const MODULE_ITYPE(Input, LinuxBackend) *backend, unsigned code,
    bool repeat) {
  bool down = MODULE_IFUNC(Input, LinuxHeld)(backend, code);
  if (code >= BTN_LEFT && code <= BTN_EXTRA) {
    MODULE_FUNC(Input, Mouse, SetButton)(
        sink->mouse, (MODULE_ENUM(Input, MouseButton))(code - BTN_LEFT), down,
        sink->events);
  } else {
    MODULE_ENUM(Input, Key) key = MODULE_IFUNC(Input, LinuxKey)(code);
    MODULE_FUNC(Input, Keyboard, SetPhysical)(sink->keyboard, key, down,
                                               repeat && down);
    if (backend->x11.display == NULL) {
      MODULE_FUNC(Input, Keyboard, SetKey)(
          sink->keyboard, key, down, repeat && down, 0U,
          MODULE_CONST(Input, Key, UNKNOWN), sink->events);
    }
  }
}

static inline void MODULE_IFUNC(Input, LinuxClose)(
    MODULE_ITYPE(Input, BackendSink) *sink,
    MODULE_ITYPE(Input, LinuxBackend) *backend, size_t slot) {
  MODULE_ITYPE(Input, LinuxDevice) *n = &backend->devices[slot];
  if (!n->used) {
    return;
  }
  if (n->effect >= 0) {
    (void)ioctl(n->fd, EVIOCRMFF, n->effect);
  }
  close(n->fd);
  n->used = false;
  if (n->controller) {
    if (sink != NULL) {
      MODULE_IFUNC(Input, SinkDisconnectController)(sink, slot);
    }
  } else if (sink != NULL) {
    for (unsigned code = 0U; code < KEY_CNT; ++code) {
      if (MODULE_IFUNC(Input, LinuxBit)(n->keys, code)) {
        MODULE_IFUNC(Input, LinuxAggregate)(sink, backend, code, false);
      }
    }
  }
}

static inline float MODULE_IFUNC(Input, LinuxNormalize)(
    int value, const struct input_absinfo *abs) {
  double span = (double)abs->maximum - abs->minimum;
  double v;
  if (span <= 0.0) {
    return 0.0f;
  }
  v = 2.0 * ((double)value - abs->minimum) / span - 1.0;
  return (float)(v < -1.0 ? -1.0 : (v > 1.0 ? 1.0 : v));
}

static inline void MODULE_IFUNC(Input, LinuxHat)(
    MODULE_ITYPE(Input, BackendSink) *sink,
    const MODULE_ITYPE(Input, LinuxBackend) *backend, size_t slot,
    unsigned hat) {
  const MODULE_ITYPE(Input, LinuxDevice) *n = &backend->devices[slot];
  MODULE_TYPE(Input, Controller) *ctrl = &sink->controllers[slot];
  MODULE_TYPE(Input, Gamepad) *pad = &sink->gamepads[slot];
  unsigned v = 0U;
  if (n->hatX[hat] < 0) {
    v |= MODULE_CONST(Input, Hat, LEFT);
  }
  if (n->hatX[hat] > 0) {
    v |= MODULE_CONST(Input, Hat, RIGHT);
  }
  if (n->hatY[hat] < 0) {
    v |= MODULE_CONST(Input, Hat, UP);
  }
  if (n->hatY[hat] > 0) {
    v |= MODULE_CONST(Input, Hat, DOWN);
  }
  MODULE_FUNC(Input, Controller, SetHat)(
      ctrl, hat, (MODULE_ENUM(Input, Hat))v, sink->unfocused, sink->events);
  if (hat == 0U && pad->mapped) {
    const unsigned masks[4] = {
        MODULE_CONST(Input, Hat, UP), MODULE_CONST(Input, Hat, DOWN),
        MODULE_CONST(Input, Hat, LEFT), MODULE_CONST(Input, Hat, RIGHT)};
    for (unsigned k = 0U; k < 4U; ++k) {
      int32_t b = pad->buttonMap[MODULE_CONST(Input, GamepadButton, UP) + k];
      if (b >= 0) {
        MODULE_FUNC(Input, Controller, SetButton)(
            ctrl, (uint32_t)b, (v & masks[k]) != 0U, sink->unfocused,
            sink->events);
      }
    }
  }
}

static inline void MODULE_IFUNC(Input, LinuxAbs)(
    MODULE_ITYPE(Input, BackendSink) *sink,
    MODULE_ITYPE(Input, LinuxBackend) *backend, size_t slot, unsigned code,
    int value) {
  MODULE_ITYPE(Input, LinuxDevice) *n = &backend->devices[slot];
  if (code >= ABS_CNT) {
    return;
  }
  if (code >= ABS_HAT0X && code <= ABS_HAT3Y) {
    unsigned hat = (code - ABS_HAT0X) / 2U;
    if ((code - ABS_HAT0X) % 2U != 0U) {
      n->hatY[hat] = value;
    } else {
      n->hatX[hat] = value;
    }
    MODULE_IFUNC(Input, LinuxHat)(sink, backend, slot, hat);
  } else if (n->axisMap[code] >= 0) {
    MODULE_FUNC(Input, Controller, SetAxis)(
        &sink->controllers[slot], (uint32_t)n->axisMap[code],
        MODULE_IFUNC(Input, LinuxNormalize)(value, &n->abs[code]),
        sink->unfocused, sink->events);
  }
}

static inline bool MODULE_IFUNC(Input, LinuxSync)(
    MODULE_ITYPE(Input, BackendSink) *sink,
    MODULE_ITYPE(Input, LinuxBackend) *backend, size_t slot) {
  MODULE_ITYPE(Input, LinuxDevice) *n = &backend->devices[slot];
  if (MODULE_IFUNC(Input, EvdevIoctl)(n->fd, EVIOCGKEY(sizeof(n->keys)),
                                      n->keys) < 0) {
    return false;
  }
  for (unsigned code = 0U; code < KEY_CNT; ++code) {
    if (n->controller) {
      if (n->buttonMap[code] >= 0) {
        MODULE_FUNC(Input, Controller, SetButton)(
            &sink->controllers[slot], (uint32_t)n->buttonMap[code],
            MODULE_IFUNC(Input, LinuxBit)(n->keys, code), sink->unfocused,
            sink->events);
      }
    } else {
      MODULE_IFUNC(Input, LinuxAggregate)(sink, backend, code, false);
    }
  }
  if (n->controller) {
    for (unsigned code = 0U; code < ABS_CNT; ++code) {
      if (n->axisMap[code] >= 0 || (code >= ABS_HAT0X && code <= ABS_HAT3Y)) {
        struct input_absinfo a;
        if (MODULE_IFUNC(Input, EvdevIoctl)(n->fd, EVIOCGABS(code), &a) == 0) {
          MODULE_IFUNC(Input, LinuxAbs)(sink, backend, slot, code, a.value);
        }
      }
    }
  }
  return true;
}

static inline void MODULE_IFUNC(Input, LinuxOpen)(
    MODULE_ITYPE(Input, BackendSink) *sink,
    MODULE_ITYPE(Input, LinuxBackend) *backend, const char *path, size_t slot) {
  unsigned char bits[(KEY_CNT + CHAR_BIT - 1) / CHAR_BIT] = {0};
  unsigned char absBits[(ABS_CNT + CHAR_BIT - 1) / CHAR_BIT] = {0};
  unsigned char ffBits[(FF_CNT + CHAR_BIT - 1) / CHAR_BIT] = {0};
  MODULE_ITYPE(Input, LinuxDevice) *n = &backend->devices[slot];
  MODULE_TYPE(Input, Controller) *ctrl;
  MODULE_TYPE(Input, Gamepad) *pad = &sink->gamepads[slot];
  struct stat st;
  char name[MODULE_CONST(Input, Limit, NAME_CAPACITY)] = {0};
  int fd = open(path, O_RDWR | O_NONBLOCK);
  bool writable = fd >= 0;
  if (fd < 0) {
    fd = open(path, O_RDONLY | O_NONBLOCK);
  }
  if (fd < 0) {
    return;
  }
  if (fcntl(fd, F_SETFD, FD_CLOEXEC) < 0 || fstat(fd, &st) < 0 ||
      MODULE_IFUNC(Input, EvdevIoctl)(fd, EVIOCGBIT(EV_KEY, sizeof(bits)),
                                      bits) < 0) {
    close(fd);
    return;
  }
  memset(n, 0, sizeof(*n));
  n->keyboard = MODULE_IFUNC(Input, LinuxBit)(bits, KEY_A);
  n->mouse = MODULE_IFUNC(Input, LinuxBit)(bits, BTN_LEFT);
  n->controller = MODULE_IFUNC(Input, LinuxBit)(bits, BTN_GAMEPAD) ||
                  MODULE_IFUNC(Input, LinuxBit)(bits, BTN_JOYSTICK);
  if (!n->controller &&
      sink->captureMode == MODULE_CONST(Input, CaptureMode, APPLICATION)) {
    close(fd);
    return;
  }
  if (!n->controller && !n->keyboard && !n->mouse) {
    close(fd);
    return;
  }
  n->fd = fd;
  n->used = true;
  n->writable = writable;
  n->effect = COSMERON_MACRO_INTERNAL_INPUT_LINUX_EFFECT_NONE;
  n->deviceNumber = st.st_rdev;
  n->inode = st.st_ino;
  {
    size_t len = 0U;
    while (len + 1U < sizeof(n->path) && path[len] != '\0') {
      n->path[len] = path[len];
      ++len;
    }
    n->path[len] = '\0';
  }
  for (unsigned code = 0U; code < KEY_CNT; ++code) {
    n->buttonMap[code] = -1;
  }
  for (unsigned code = 0U; code < ABS_CNT; ++code) {
    n->axisMap[code] = -1;
  }
  if (n->controller) {
    (void)MODULE_IFUNC(Input, EvdevIoctl)(fd, EVIOCGNAME(sizeof(name)), name);
    name[sizeof(name) - 1U] = '\0';
    ctrl = MODULE_IFUNC(Input, SinkConnectController)(sink, slot, name);
    if (ctrl == NULL) {
      close(fd);
      n->used = false;
      return;
    }
    {
      struct input_id identity;
      if (MODULE_IFUNC(Input, EvdevIoctl)(fd, EVIOCGID, &identity) == 0) {
        ctrl->vendor = identity.vendor;
        ctrl->product = identity.product;
      }
    }
    for (unsigned code = BTN_MISC;
         code < KEY_CNT &&
         ctrl->buttonCount < MODULE_CONST(Input, Limit, MAX_BUTTONS);
         ++code) {
      if (MODULE_IFUNC(Input, LinuxBit)(bits, code)) {
        n->buttonMap[code] = (int)ctrl->buttonCount++;
      }
    }
    (void)MODULE_IFUNC(Input, EvdevIoctl)(fd, EVIOCGBIT(EV_ABS, sizeof(absBits)),
                                          absBits);
    for (unsigned code = 0U; code < ABS_CNT; ++code) {
      if (MODULE_IFUNC(Input, LinuxBit)(absBits, code)) {
        if (MODULE_IFUNC(Input, EvdevIoctl)(fd, EVIOCGABS(code),
                                            &n->abs[code]) < 0) {
          continue;
        }
        if (code >= ABS_HAT0X && code <= ABS_HAT3Y) {
          unsigned count = (code - ABS_HAT0X) / 2U + 1U;
          if (count > ctrl->hatCount) {
            ctrl->hatCount = count;
          }
        } else if (ctrl->axisCount < MODULE_CONST(Input, Limit, MAX_AXES)) {
          n->axisMap[code] = (int)ctrl->axisCount++;
        }
      }
    }
    pad->mapped = MODULE_IFUNC(Input, LinuxBit)(bits, BTN_SOUTH) &&
                  MODULE_IFUNC(Input, LinuxBit)(bits, BTN_EAST) &&
                  n->axisMap[ABS_X] >= 0 && n->axisMap[ABS_Y] >= 0;
    if (pad->mapped) {
      const unsigned b[MODULE_CONST(Input, GamepadButton, COUNT)] = {
          BTN_SOUTH, BTN_EAST,   BTN_WEST,       BTN_NORTH,     BTN_TL,
          BTN_TR,    BTN_THUMBL, BTN_THUMBR,     BTN_SELECT,    BTN_START,
          BTN_MODE,  BTN_DPAD_UP, BTN_DPAD_DOWN, BTN_DPAD_LEFT, BTN_DPAD_RIGHT};
      const unsigned a[MODULE_CONST(Input, GamepadAxis, COUNT)] = {
          ABS_X, ABS_Y, ABS_RX, ABS_RY, ABS_Z, ABS_RZ};
      for (unsigned code = 0U; code < MODULE_CONST(Input, GamepadButton, COUNT);
           ++code) {
        pad->buttonMap[code] = n->buttonMap[b[code]];
      }
      for (unsigned code = 0U; code < MODULE_CONST(Input, GamepadAxis, COUNT);
           ++code) {
        pad->axisMap[code] = n->axisMap[a[code]];
      }
      if (MODULE_IFUNC(Input, LinuxBit)(absBits, ABS_HAT0X) &&
          MODULE_IFUNC(Input, LinuxBit)(absBits, ABS_HAT0Y) &&
          ctrl->buttonCount + 4U <= MODULE_CONST(Input, Limit, MAX_BUTTONS)) {
        for (unsigned code = MODULE_CONST(Input, GamepadButton, UP);
             code <= MODULE_CONST(Input, GamepadButton, RIGHT); ++code) {
          pad->buttonMap[code] = (int32_t)ctrl->buttonCount++;
        }
      }
    }
    (void)MODULE_IFUNC(Input, EvdevIoctl)(fd, EVIOCGBIT(EV_FF, sizeof(ffBits)),
                                          ffBits);
    ctrl->rumble = writable && MODULE_IFUNC(Input, LinuxBit)(ffBits, FF_RUMBLE);
  }
  {
    unsigned char relBits[(REL_CNT + CHAR_BIT - 1) / CHAR_BIT] = {0};
    (void)MODULE_IFUNC(Input, EvdevIoctl)(fd, EVIOCGBIT(EV_REL, sizeof(relBits)),
                                          relBits);
#ifdef REL_WHEEL_HI_RES
    n->preciseY = MODULE_IFUNC(Input, LinuxBit)(relBits, REL_WHEEL_HI_RES);
    n->preciseX = MODULE_IFUNC(Input, LinuxBit)(relBits, REL_HWHEEL_HI_RES);
#endif
  }
  if (!MODULE_IFUNC(Input, LinuxSync)(sink, backend, slot)) {
    MODULE_IFUNC(Input, LinuxClose)(sink, backend, slot);
  }
}

static inline MODULE_ENUM(Input, BackendKind) MODULE_IFUNC(
    Input, Backend, Kind)(void) {
  return MODULE_CONST(Input, BackendKind, LINUX_EVDEV);
}

static inline void MODULE_IFUNC(Input, Backend, Destroy)(
    MODULE_ITYPE(Input, BackendSink) *sink, void **backendState) {
  if (backendState == NULL || *backendState == NULL) {
    return;
  }
  MODULE_ITYPE(Input, LinuxBackend) *backend =
      (MODULE_ITYPE(Input, LinuxBackend) *)*backendState;
  for (size_t i = 0U; i < MODULE_CONST(Input, Limit, DEVICE_CAPACITY); ++i) {
    MODULE_IFUNC(Input, LinuxClose)(sink, backend, i);
  }
  MODULE_IFUNC(Input, XCleanup)(&backend->x11);
  (void)MODULE_CALL(Memory, Alloc, Free, (backendState));
}

static inline OPSTATUS MODULE_IFUNC(Input, Backend, Update)(
    MODULE_ITYPE(Input, BackendSink) *sink, void **backendState) {
  if (*backendState == NULL) {
    OPSTATUS allocStatus = MODULE_CALL(
        Memory, Alloc, ZeroBytes,
        (backendState, sizeof(MODULE_ITYPE(Input, LinuxBackend))));
    if (allocStatus != STATUS_CONST(SUCCESS)) {
      return allocStatus;
    }
  }
  MODULE_ITYPE(Input, LinuxBackend) *backend =
      (MODULE_ITYPE(Input, LinuxBackend) *)*backendState;
  bool available = false;
  bool mouse = false;
  time_t now = time(NULL);

  if (sink->captureMode == MODULE_CONST(Input, CaptureMode, NATIVE)) {
    (void)MODULE_IFUNC(Input, XStart)(&backend->x11);
  }
  if (backend->scanTime != now || backend->scanTime == 0) {
    DIR *dir;
    struct dirent *entry;
    backend->scanTime = now;
    for (size_t i = 0U; i < sink->deviceCapacity; ++i) {
      if (backend->devices[i].used) {
        struct stat st;
        if (stat(backend->devices[i].path, &st) < 0 ||
            st.st_rdev != backend->devices[i].deviceNumber ||
            st.st_ino != backend->devices[i].inode) {
          MODULE_IFUNC(Input, LinuxClose)(sink, backend, i);
        }
      }
    }
    dir = opendir("/dev/input");
    if (dir != NULL) {
      while ((entry = readdir(dir)) != NULL) {
        char path[COSMERON_MACRO_INTERNAL_INPUT_LINUX_PATH_CAPACITY];
        size_t freeSlot = sink->deviceCapacity;
        bool exists = false;
        int length;
        if (strncmp(entry->d_name, "event", 5U) != 0) {
          continue;
        }
        length = snprintf(path, sizeof(path), "/dev/input/%s", entry->d_name);
        if (length < 0 || (size_t)length >= sizeof(path)) {
          continue;
        }
        for (size_t i = 0U; i < sink->deviceCapacity; ++i) {
          if (!backend->devices[i].used) {
            if (freeSlot == sink->deviceCapacity) {
              freeSlot = i;
            }
          } else if (strcmp(backend->devices[i].path, path) == 0) {
            exists = true;
          }
        }
        if (!exists && freeSlot < sink->deviceCapacity) {
          MODULE_IFUNC(Input, LinuxOpen)(sink, backend, path, freeSlot);
        }
      }
      closedir(dir);
    }
  }

  for (size_t i = 0U; i < sink->deviceCapacity; ++i) {
    if (!backend->devices[i].used) {
      continue;
    }
    MODULE_ITYPE(Input, LinuxDevice) *n = &backend->devices[i];
    struct input_event e;
    unsigned budget = COSMERON_MACRO_INTERNAL_INPUT_LINUX_READ_BUDGET;
    ssize_t bytes = -1;
    while (budget > 0U) {
      --budget;
      bytes = read(n->fd, &e, sizeof(e));
      if (bytes != (ssize_t)sizeof(e)) {
        break;
      }
      if (e.type == EV_SYN && e.code == SYN_DROPPED) {
        n->dropped = true;
        if (sink->events != NULL) {
          ++sink->events->dropped;
        }
        continue;
      }
      if (n->dropped) {
        if (e.type == EV_SYN && e.code == SYN_REPORT) {
          MODULE_TYPE(Input, Event) reset = {0};
          n->dropped = false;
          if (!MODULE_IFUNC(Input, LinuxSync)(sink, backend, i)) {
            MODULE_IFUNC(Input, LinuxClose)(sink, backend, i);
            break;
          }
          reset.type = MODULE_CONST(Input, EventType, DEVICE_RESET);
          reset.controller = n->controller ? sink->controllers[i].id : 0U;
          MODULE_FUNC(Input, EventQueue, Push)(sink->events, reset);
        }
        continue;
      }
      if (e.type == EV_KEY && e.code < KEY_CNT) {
        MODULE_IFUNC(Input, LinuxSetBit)(n->keys, e.code, e.value != 0);
        if (n->controller && n->buttonMap[e.code] >= 0) {
          MODULE_FUNC(Input, Controller, SetButton)(
              &sink->controllers[i], (uint32_t)n->buttonMap[e.code],
              e.value != 0, sink->unfocused, sink->events);
        } else if (!n->controller) {
          MODULE_IFUNC(Input, LinuxAggregate)(sink, backend, e.code,
                                              e.value == 2);
        }
      } else if (n->controller && e.type == EV_ABS) {
        MODULE_IFUNC(Input, LinuxAbs)(sink, backend, i, e.code, e.value);
      } else if (!n->controller && e.type == EV_ABS) {
        if (e.code == ABS_X) {
          sink->mouse->x = (float)e.value;
        }
        if (e.code == ABS_Y) {
          sink->mouse->y = (float)e.value;
        }
      } else if (!n->controller && e.type == EV_REL) {
        if (e.code == REL_X) {
          sink->mouse->x += (float)e.value;
          MODULE_FUNC(Input, Mouse, AddDelta)(sink->mouse, (float)e.value, 0.0f,
                                              sink->events);
        }
        if (e.code == REL_Y) {
          sink->mouse->y += (float)e.value;
          MODULE_FUNC(Input, Mouse, AddDelta)(sink->mouse, 0.0f, (float)e.value,
                                              sink->events);
        }
        if (e.code == REL_HWHEEL && !n->preciseX) {
          MODULE_FUNC(Input, Mouse, AddScroll)(sink->mouse, (float)e.value,
                                               0.0f, sink->events);
        }
        if (e.code == REL_WHEEL && !n->preciseY) {
          MODULE_FUNC(Input, Mouse, AddScroll)(sink->mouse, 0.0f,
                                               (float)e.value, sink->events);
        }
#ifdef REL_WHEEL_HI_RES
        if (e.code == REL_HWHEEL_HI_RES) {
          MODULE_FUNC(Input, Mouse, AddScroll)(
              sink->mouse, (float)e.value / 120.0f, 0.0f, sink->events);
        }
        if (e.code == REL_WHEEL_HI_RES) {
          MODULE_FUNC(Input, Mouse, AddScroll)(
              sink->mouse, 0.0f, (float)e.value / 120.0f, sink->events);
        }
#endif
      }
    }
    if (n->used && (bytes == 0 || (bytes < 0 && errno != EAGAIN &&
                                   errno != EWOULDBLOCK && errno != EINTR))) {
      MODULE_IFUNC(Input, LinuxClose)(sink, backend, i);
    }
    if (n->used) {
      mouse |= n->mouse;
      if (n->controller) {
        *sink->capabilities |= MODULE_CONST(Input, Capability, CONTROLLERS);
      }
      if (n->keyboard) {
        *sink->capabilities |= MODULE_CONST(Input, Capability, KEYBOARD) |
                               MODULE_CONST(Input, Capability, PHYSICAL_KEYS);
      }
      if (n->mouse) {
        *sink->capabilities |= MODULE_CONST(Input, Capability, MOUSE_BUTTONS) |
                               MODULE_CONST(Input, Capability, RAW_MOTION) |
                               MODULE_CONST(Input, Capability, SCROLL);
      }
      if (n->preciseX || n->preciseY) {
        *sink->capabilities |=
            MODULE_CONST(Input, Capability, PRECISE_SCROLL);
      }
    }
    available |= n->used;
  }

  available |= MODULE_IFUNC(Input, XUpdate)(sink, &backend->x11, true, !mouse);
  return available ? STATUS_CONST(SUCCESS) : STATUS_CONST(NOT_AVAILABLE);
}

static inline OPSTATUS MODULE_IFUNC(Input, Backend, Rumble)(
    MODULE_ITYPE(Input, BackendSink) *sink, void *backendState, size_t slot,
    float low, float high, uint32_t ms) {
  MODULE_ITYPE(Input, LinuxBackend) *backend =
      (MODULE_ITYPE(Input, LinuxBackend) *)backendState;
  if (backend == NULL || slot >= sink->deviceCapacity ||
      !sink->controllers[slot].rumble) {
    return STATUS_CONST(NOT_SUPPORTED);
  }
  if (ms > UINT16_MAX) {
    return STATUS_CONST(OUT_OF_RANGE);
  }
  MODULE_ITYPE(Input, LinuxDevice) *n = &backend->devices[slot];
  struct ff_effect effect;
  struct input_event event;
  memset(&event, 0, sizeof(event));
  event.type = EV_FF;
  if (ms == 0U || (low == 0.0f && high == 0.0f)) {
    if (n->effect < 0) {
      return STATUS_CONST(SUCCESS);
    }
    event.code = (uint16_t)n->effect;
    return write(n->fd, &event, sizeof(event)) == (ssize_t)sizeof(event)
               ? STATUS_CONST(SUCCESS)
               : STATUS_CONST(GENERIC_ERROR);
  }
  memset(&effect, 0, sizeof(effect));
  effect.type = FF_RUMBLE;
  effect.id = (int16_t)n->effect;
  effect.u.rumble.strong_magnitude = (uint16_t)(low * UINT16_MAX);
  effect.u.rumble.weak_magnitude = (uint16_t)(high * UINT16_MAX);
  effect.replay.length = (uint16_t)ms;
  if (MODULE_IFUNC(Input, EvdevIoctl)(n->fd, EVIOCSFF, &effect) < 0) {
    return STATUS_CONST(GENERIC_ERROR);
  }
  n->effect = effect.id;
  event.code = (uint16_t)effect.id;
  event.value = 1;
  return write(n->fd, &event, sizeof(event)) == (ssize_t)sizeof(event)
             ? STATUS_CONST(SUCCESS)
             : STATUS_CONST(GENERIC_ERROR);
}

/* EOF */
