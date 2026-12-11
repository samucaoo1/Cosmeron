#pragma once

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>
#if OS_DRAGONFLY
#include <bus/u4b/usb.h>
#include <bus/u4b/usb_ioctl.h>
#elif !OS_OPENBSD
#include <dev/usb/usb.h>
#endif
#include <usbhid.h>
#include "../Shared/Dynamic.inc"
#include "../Shared/HID.inc"
#include "../Shared/X11.inc"

/* ========================================================================== */
/* BSD usbhid + X11 Backend (Context-Owned, Zero SDL, Zero Globals)           */
/* ========================================================================== */

#define COSMERON_MACRO_INTERNAL_INPUT_BSD_HID_FIELDS                           \
  (MODULE_CONST(Input, Limit, MAX_BUTTONS) +                                   \
   MODULE_CONST(Input, Limit, MAX_AXES) +                                      \
   MODULE_CONST(Input, Limit, MAX_HATS))
#define COSMERON_MACRO_INTERNAL_INPUT_BSD_HID_REPORT_SIZE 4096

typedef struct MODULE_ITYPE(Input, BSDHIDDevice) {
  bool used;
  int fd;
  int reportSize;
  dev_t device;
  ino_t inode;
  hid_item_t fields[COSMERON_MACRO_INTERNAL_INPUT_BSD_HID_FIELDS];
  unsigned kinds[COSMERON_MACRO_INTERNAL_INPUT_BSD_HID_FIELDS];
  unsigned indices[COSMERON_MACRO_INTERNAL_INPUT_BSD_HID_FIELDS];
  unsigned count;
} MODULE_ITYPE(Input, BSDHIDDevice);

typedef struct MODULE_ITYPE(Input, BSDBackend) {
  MODULE_ITYPE(Input, XState) x11;
  void *library;
  bool ready;
  bool scanned;
  time_t scanTime;
  report_desc_t (*descriptor)(int);
  void (*dispose)(report_desc_t);
  hid_data_t (*parse)(report_desc_t, int, int);
  void (*end)(hid_data_t);
  int (*item)(hid_data_t, hid_item_t *);
  int (*size)(report_desc_t, enum hid_kind, int);
  MODULE_ITYPE(Input, BSDHIDDevice)
      slots[MODULE_CONST(Input, Limit, DEVICE_CAPACITY)];
} MODULE_ITYPE(Input, BSDBackend);

static inline void MODULE_IFUNC(Input, BSDHIDClose)(
    MODULE_ITYPE(Input, BackendSink) *sink,
    MODULE_ITYPE(Input, BSDBackend) *s, size_t slot) {
  MODULE_ITYPE(Input, BSDHIDDevice) *n = &s->slots[slot];
  if (!n->used) {
    return;
  }
  close(n->fd);
  memset(n, 0, sizeof(*n));
  if (sink != NULL) {
    MODULE_IFUNC(Input, SinkDisconnectController)(sink, slot);
  }
}

static inline bool MODULE_IFUNC(Input, BSDHIDStart)(
    MODULE_ITYPE(Input, BSDBackend) *s) {
  if (s->ready) {
    return true;
  }
  s->library = dlopen("libusbhid.so", RTLD_LOCAL | RTLD_LAZY);
  if (s->library == NULL) {
    return false;
  }
#define COSMERON_MACRO_INTERNAL_INPUT_BSD_LOAD(FIELD, NAME)                    \
  COSMERON_MACRO_INTERNAL_INPUT_DLSYM(s->library, s->FIELD, NAME);             \
  if (!s->FIELD) {                                                             \
    goto unavailable;                                                          \
  }
  COSMERON_MACRO_INTERNAL_INPUT_BSD_LOAD(descriptor, "hid_get_report_desc");
  COSMERON_MACRO_INTERNAL_INPUT_BSD_LOAD(dispose, "hid_dispose_report_desc");
  COSMERON_MACRO_INTERNAL_INPUT_BSD_LOAD(parse, "hid_start_parse");
  COSMERON_MACRO_INTERNAL_INPUT_BSD_LOAD(end, "hid_end_parse");
  COSMERON_MACRO_INTERNAL_INPUT_BSD_LOAD(item, "hid_get_item");
  COSMERON_MACRO_INTERNAL_INPUT_BSD_LOAD(size, "hid_report_size");
#undef COSMERON_MACRO_INTERNAL_INPUT_BSD_LOAD
  s->ready = true;
  return true;
unavailable:
  (void)dlclose(s->library);
  s->library = NULL;
  return false;
}

static inline void MODULE_IFUNC(Input, BSDHIDOpen)(
    MODULE_ITYPE(Input, BackendSink) *sink,
    MODULE_ITYPE(Input, BSDBackend) *s, const char *path) {
  MODULE_ITYPE(Input, BSDHIDDevice) *n;
  MODULE_TYPE(Input, Controller) *ctrl;
  struct stat st;
  report_desc_t descriptor;
  hid_data_t parser;
  hid_item_t item;
  size_t slot;
  int fd;
  int id = 0;
  int length;
  bool controller = false;
  unsigned buttons = 0U;
  unsigned axes = 0U;
  unsigned hats = 0U;
  if (stat(path, &st) < 0 || !S_ISCHR(st.st_mode)) {
    return;
  }
  for (size_t i = 0U; i < sink->deviceCapacity; ++i) {
    if (s->slots[i].used && s->slots[i].device == st.st_rdev &&
        s->slots[i].inode == st.st_ino) {
      return;
    }
  }
  for (slot = 0U; slot < sink->deviceCapacity; ++slot) {
    if (!sink->controllers[slot].connected && !s->slots[slot].used) {
      break;
    }
  }
  if (slot == sink->deviceCapacity) {
    return;
  }
  fd = open(path, O_RDONLY | O_NONBLOCK);
  if (fd < 0) {
    return;
  }
#if OS_OPENBSD
  if (fcntl(fd, F_SETFD, FD_CLOEXEC) < 0 ||
      ioctl(fd, _IOR('U', 25, int), &id) < 0) {
#else
  if (fcntl(fd, F_SETFD, FD_CLOEXEC) < 0 ||
      ioctl(fd, USB_GET_REPORT_ID, &id) < 0) {
#endif
    close(fd);
    return;
  }
  descriptor = s->descriptor(fd);
  if (!descriptor) {
    close(fd);
    return;
  }
  length = s->size(descriptor, hid_input, id);
  if (length <= 0 ||
      length > COSMERON_MACRO_INTERNAL_INPUT_BSD_HID_REPORT_SIZE) {
    s->dispose(descriptor);
    close(fd);
    return;
  }
  parser = s->parse(
      descriptor,
      (1 << hid_input) | (1 << hid_collection) | (1 << hid_endcollection), -1);
  if (!parser) {
    s->dispose(descriptor);
    close(fd);
    return;
  }
  n = &s->slots[slot];
  memset(n, 0, sizeof(*n));
  while (s->item(parser, &item)) {
    uint32_t page = HID_PAGE(item.usage);
    uint32_t usage = HID_USAGE(item.usage);
    unsigned kind;
    unsigned index;
    if (item.kind == hid_collection &&
        MODULE_IFUNC(Input, HIDController)(page, usage)) {
      controller = true;
    }
    if (item.kind != hid_input || item.report_ID != id ||
        (item.flags & 7) != 2 || item.report_size <= 0 ||
        item.report_size > 32) {
      continue;
    }
    if ((uint64_t)item.pos + (unsigned)item.report_size >
        (uint64_t)length * 8U) {
      continue;
    }
    if (page == 9U && buttons < MODULE_CONST(Input, Limit, MAX_BUTTONS)) {
      kind = 0U;
      index = buttons++;
    } else if (MODULE_IFUNC(Input, HIDAxis)(page, usage) &&
               axes < MODULE_CONST(Input, Limit, MAX_AXES)) {
      kind = 1U;
      index = axes++;
    } else if (page == 1U && usage == 0x39U &&
               hats < MODULE_CONST(Input, Limit, MAX_HATS)) {
      kind = 2U;
      index = hats++;
    } else {
      continue;
    }
    n->fields[n->count] = item;
    n->kinds[n->count] = kind;
    n->indices[n->count++] = index;
    if (n->count == COSMERON_MACRO_INTERNAL_INPUT_BSD_HID_FIELDS) {
      break;
    }
  }
  s->end(parser);
  s->dispose(descriptor);
  if (!controller || n->count == 0U) {
    close(fd);
    memset(n, 0, sizeof(*n));
    return;
  }
  ctrl = MODULE_IFUNC(Input, SinkConnectController)(sink, slot, path);
  if (ctrl == NULL) {
    close(fd);
    memset(n, 0, sizeof(*n));
    return;
  }
  n->fd = fd;
  n->used = true;
  n->reportSize = length;
  n->device = st.st_rdev;
  n->inode = st.st_ino;
  ctrl->buttonCount = buttons;
  ctrl->axisCount = axes;
  ctrl->hatCount = hats;
}

static inline void MODULE_IFUNC(Input, BSDHIDScan)(
    MODULE_ITYPE(Input, BackendSink) *sink,
    MODULE_ITYPE(Input, BSDBackend) *s) {
#if OS_OPENBSD
  const char *directory = "/dev/ujoy";
#else
  const char *directory = "/dev";
#endif
  DIR *dir = opendir(directory);
  struct dirent *entry;
  if (dir == NULL) {
    return;
  }
  while ((entry = readdir(dir)) != NULL) {
    char path[512];
    const char *name = entry->d_name;
    const char *number;
#if OS_OPENBSD
    number = name;
#else
    if (strncmp(name, "uhid", 4U) != 0) {
      continue;
    }
    number = name + 4;
#endif
    if (*number == '\0') {
      continue;
    }
    while (*number >= '0' && *number <= '9') {
      ++number;
    }
    if (*number != '\0') {
      continue;
    }
    if (snprintf(path, sizeof(path), "%s/%s", directory, name) >=
        (int)sizeof(path)) {
      continue;
    }
    MODULE_IFUNC(Input, BSDHIDOpen)(sink, s, path);
  }
  closedir(dir);
}

static inline void MODULE_IFUNC(Input, BSDHIDReport)(
    MODULE_ITYPE(Input, BackendSink) *sink,
    MODULE_ITYPE(Input, BSDBackend) *s, size_t slot,
    const unsigned char *report, size_t length) {
  MODULE_ITYPE(Input, BSDHIDDevice) *n = &s->slots[slot];
  MODULE_TYPE(Input, Controller) *ctrl = &sink->controllers[slot];
  for (unsigned i = 0U; i < n->count; ++i) {
    const hid_item_t *field = &n->fields[i];
    int64_t value;
    double maximum = field->logical_minimum < 0
                         ? (double)field->logical_maximum
                         : (double)(uint32_t)field->logical_maximum;
    if (!MODULE_IFUNC(Input, HIDBits)(report, length, field->pos,
                                      (unsigned)field->report_size,
                                      field->logical_minimum < 0, &value)) {
      continue;
    }
    if (n->kinds[i] == 0U) {
      MODULE_FUNC(Input, Controller, SetButton)(
          ctrl, n->indices[i], value != 0, sink->unfocused, sink->events);
    } else if (n->kinds[i] == 1U) {
      MODULE_FUNC(Input, Controller, SetAxis)(
          ctrl, n->indices[i],
          MODULE_IFUNC(Input, HIDNormalize)((double)value,
                                            field->logical_minimum, maximum),
          sink->unfocused, sink->events);
    } else {
      MODULE_FUNC(Input, Controller, SetHat)(
          ctrl, n->indices[i],
          MODULE_IFUNC(Input, HIDHat)(value, field->logical_minimum,
                                      field->logical_maximum),
          sink->unfocused, sink->events);
    }
  }
}

static inline MODULE_ENUM(Input, BackendKind) MODULE_IFUNC(
    Input, Backend, Kind)(void) {
  return MODULE_CONST(Input, BackendKind, BSD_USBHID);
}

static inline void MODULE_IFUNC(Input, Backend, Destroy)(
    MODULE_ITYPE(Input, BackendSink) *sink, void **backendState) {
  if (backendState == NULL || *backendState == NULL) {
    return;
  }
  MODULE_ITYPE(Input, BSDBackend) *s =
      (MODULE_ITYPE(Input, BSDBackend) *)*backendState;
  for (size_t i = 0U; i < MODULE_CONST(Input, Limit, DEVICE_CAPACITY); ++i) {
    MODULE_IFUNC(Input, BSDHIDClose)(sink, s, i);
  }
  if (s->library != NULL) {
    (void)dlclose(s->library);
  }
  MODULE_IFUNC(Input, XCleanup)(&s->x11);
  (void)MODULE_CALL(Memory, Alloc, Free, (backendState));
}

static inline OPSTATUS MODULE_IFUNC(Input, Backend, Update)(
    MODULE_ITYPE(Input, BackendSink) *sink, void **backendState) {
  if (*backendState == NULL) {
    OPSTATUS allocStatus = MODULE_CALL(
        Memory, Alloc, ZeroBytes,
        (backendState, sizeof(MODULE_ITYPE(Input, BSDBackend))));
    if (allocStatus != STATUS_CONST(SUCCESS)) {
      return allocStatus;
    }
  }
  MODULE_ITYPE(Input, BSDBackend) *s =
      (MODULE_ITYPE(Input, BSDBackend) *)*backendState;
  bool available = MODULE_IFUNC(Input, XUpdate)(sink, &s->x11, true, true);
  if (MODULE_IFUNC(Input, BSDHIDStart)(s)) {
    time_t now = time(NULL);
    if (!s->scanned || now != s->scanTime) {
      MODULE_IFUNC(Input, BSDHIDScan)(sink, s);
      s->scanned = true;
      s->scanTime = now;
    }
    for (size_t slot = 0U; slot < sink->deviceCapacity; ++slot) {
      MODULE_ITYPE(Input, BSDHIDDevice) *n = &s->slots[slot];
      unsigned budget = 64U;
      if (!n->used) {
        continue;
      }
      while (budget-- > 0U) {
        unsigned char report[COSMERON_MACRO_INTERNAL_INPUT_BSD_HID_REPORT_SIZE];
        ssize_t length = read(n->fd, report, (size_t)n->reportSize);
        if (length < 0 && errno == EINTR) {
          continue;
        }
        if (length < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
          break;
        }
        if (length <= 0) {
          MODULE_IFUNC(Input, BSDHIDClose)(sink, s, slot);
          break;
        }
        if (length != n->reportSize) {
          if (sink->events != NULL) {
            ++sink->events->dropped;
          }
          continue;
        }
        MODULE_IFUNC(Input, BSDHIDReport)(sink, s, slot, report,
                                          (size_t)length);
      }
      available |= n->used;
    }
    if (available) {
      *sink->capabilities |= MODULE_CONST(Input, Capability, CONTROLLERS);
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
