#pragma once

#if (OS_LINUX || OS_BSD) && !OS_ANDROID && !OS_OHOS &&                         \
    !defined(GRAPHICS_WINDOW_DISABLE_WAYLAND)

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

typedef struct MODULE_ITYPE(Graphics, WaylandState) {
  int fd;
  uint32_t nextId;
  uint32_t compositorId;
  uint32_t shmId;
  uint32_t xdgWmBaseId;
  uint32_t seatId;
  uint32_t pointerId;
  uint32_t keyboardId;
  uint32_t surfaceId;
  uint32_t xdgSurfaceId;
  uint32_t xdgToplevelId;
  uint32_t shmPoolId;
  uint32_t bufferIds[2];
  bool bufferBusy[2];
  uint32_t activeBuffer;
  uint32_t syncCallbackId;
  bool syncDone;
  bool configured;
  uint32_t *shmPixels;
  size_t shmBytes;
  uint32_t shmWidth;
  uint32_t shmHeight;
  uint32_t modifiers;
  uint8_t rxBuf[8192];
  size_t rxLen;
  MODULE_TYPE(Graphics, WindowEvent)
      events[MODULE_CONST(Graphics, WindowLimit, EVENT_CAPACITY)];
  size_t head;
  size_t count;
} MODULE_ITYPE(Graphics, WaylandState);

static inline size_t MODULE_IFUNC(Graphics, Window, WaylandAlign4)(size_t n) {
  return (n + 3U) & ~(size_t)3U;
}

static inline void MODULE_IFUNC(Graphics, Window, WaylandPackHeader)(
    uint32_t *outWords, uint32_t objId, uint16_t opcode, uint16_t sizeBytes) {
  outWords[0] = objId;
  outWords[1] = ((uint32_t)sizeBytes << 16U) | (uint32_t)opcode;
}

static inline OPSTATUS MODULE_IFUNC(Graphics, Window, WaylandSendMsg)(
    int fd, const void *buf, size_t len, int sendFd) {
  struct msghdr msg = {0};
  struct iovec iov;
  union {
    struct cmsghdr align;
    char data[CMSG_SPACE(sizeof(int))];
  } ctrl;
  ssize_t sent;

  iov.iov_base = (void *)(uintptr_t)buf;
  iov.iov_len = len;
  msg.msg_iov = &iov;
  msg.msg_iovlen = 1;
  if (sendFd >= 0) {
    struct cmsghdr *cmsg;
    memset(&ctrl, 0, sizeof(ctrl));
    msg.msg_control = ctrl.data;
    msg.msg_controllen = sizeof(ctrl.data);
    cmsg = CMSG_FIRSTHDR(&msg);
    cmsg->cmsg_level = SOL_SOCKET;
    cmsg->cmsg_type = SCM_RIGHTS;
    cmsg->cmsg_len = CMSG_LEN(sizeof(int));
    memcpy(CMSG_DATA(cmsg), &sendFd, sizeof(int));
  }
  sent = sendmsg(fd, &msg, 0);
  if (sent < 0 || (size_t)sent != len) {
    return STATUS_CONST(GENERIC_ERROR);
  }
  return STATUS_CONST(SUCCESS);
}

static inline size_t MODULE_IFUNC(Graphics, Window, WaylandPackStr)(
    uint32_t *dst, const char *str) {
  size_t slen = strlen(str) + 1U;
  size_t words = MODULE_IFUNC(Graphics, Window, WaylandAlign4)(slen) / 4U;
  dst[0] = (uint32_t)slen;
  memset(dst + 1, 0, words * 4U);
  memcpy(dst + 1, str, slen);
  return 1U + words;
}

static inline void MODULE_IFUNC(Graphics, Window, WaylandPush)(
    MODULE_ITYPE(Graphics, WaylandState) *s,
    MODULE_TYPE(Graphics, WindowEvent) e) {
  size_t cap = (size_t)MODULE_CONST(Graphics, WindowLimit, EVENT_CAPACITY);
  if (s->count == cap) {
    return;
  }
  s->events[(s->head + s->count++) % cap] = e;
}

static inline MODULE_ENUM(Input, Key)
MODULE_IFUNC(Graphics, Window, WaylandEvdevKey)(uint32_t code) {
  switch (code) {
    case 1U: return MODULE_NS(Input, Key, ESCAPE);
    case 14U: return MODULE_NS(Input, Key, BACKSPACE);
    case 15U: return MODULE_NS(Input, Key, TAB);
    case 28U: return MODULE_NS(Input, Key, ENTER);
    case 57U: return MODULE_NS(Input, Key, SPACE);
    case 102U: return MODULE_NS(Input, Key, HOME);
    case 103U: return MODULE_NS(Input, Key, UP);
    case 104U: return MODULE_NS(Input, Key, PAGE_UP);
    case 105U: return MODULE_NS(Input, Key, LEFT);
    case 106U: return MODULE_NS(Input, Key, RIGHT);
    case 107U: return MODULE_NS(Input, Key, END);
    case 108U: return MODULE_NS(Input, Key, DOWN);
    case 109U: return MODULE_NS(Input, Key, PAGE_DOWN);
    case 111U: return MODULE_NS(Input, Key, DELETE);
    default: break;
  }
  if (code >= 2U && code <= 10U) {
    return (MODULE_ENUM(Input, Key))(MODULE_NS(Input, Key, DIGIT_1) +
                                     (code - 2U));
  }
  if (code == 11U) {
    return MODULE_NS(Input, Key, DIGIT_0);
  }
  if (code >= 59U && code <= 68U) {
    return (MODULE_ENUM(Input, Key))(MODULE_NS(Input, Key, F1) + (code - 59U));
  }
  if (code == 87U) { return MODULE_NS(Input, Key, F11); }
  if (code == 88U) { return MODULE_NS(Input, Key, F12); }
  return MODULE_NS(Input, Key, UNKNOWN);
}

static inline void MODULE_IFUNC(Graphics, Window, WaylandBindGlobal)(
    MODULE_ITYPE(Graphics, WaylandState) *s, uint32_t name, const char *iface,
    uint32_t version, uint32_t targetVer, uint32_t *outId) {
  uint32_t buf[32];
  size_t pos = 2U;
  uint32_t id = s->nextId++;
  uint32_t bindVer = version < targetVer ? version : targetVer;
  buf[pos++] = name;
  pos += MODULE_IFUNC(Graphics, Window, WaylandPackStr)(buf + pos, iface);
  buf[pos++] = bindVer;
  buf[pos++] = id;
  MODULE_IFUNC(Graphics, Window, WaylandPackHeader)(
      buf, 2U, 0U, (uint16_t)(pos * 4U));
  if (MODULE_IFUNC(Graphics, Window, WaylandSendMsg)(s->fd, buf, pos * 4U,
                                                     -1) ==
      STATUS_CONST(SUCCESS)) {
    *outId = id;
  }
}

static inline void MODULE_IFUNC(Graphics, Window, WaylandHandleEvent)(
    MODULE_ITYPE(Graphics, WaylandState) *s, MODULE_TYPE(Graphics, Window) *w,
    uint32_t objId, uint16_t opcode, const uint32_t *payload,
    size_t payloadWords) {
  if (objId == 2U && opcode == 0U && payloadWords >= 3U) {
    uint32_t name = payload[0];
    uint32_t strLen = payload[1];
    size_t strWords = MODULE_IFUNC(Graphics, Window, WaylandAlign4)(strLen) / 4U;
    if (2U + strWords < payloadWords) {
      const char *iface = (const char *)(payload + 2);
      uint32_t ver = payload[2U + strWords];
      if (strcmp(iface, "wl_compositor") == 0 && !s->compositorId) {
        MODULE_IFUNC(Graphics, Window, WaylandBindGlobal)(
            s, name, iface, ver, 4U, &s->compositorId);
      } else if (strcmp(iface, "wl_shm") == 0 && !s->shmId) {
        MODULE_IFUNC(Graphics, Window, WaylandBindGlobal)(s, name, iface, ver,
                                                          1U, &s->shmId);
      } else if (strcmp(iface, "xdg_wm_base") == 0 && !s->xdgWmBaseId) {
        MODULE_IFUNC(Graphics, Window, WaylandBindGlobal)(
            s, name, iface, ver, 1U, &s->xdgWmBaseId);
      } else if (strcmp(iface, "wl_seat") == 0 && !s->seatId) {
        MODULE_IFUNC(Graphics, Window, WaylandBindGlobal)(s, name, iface, ver,
                                                          5U, &s->seatId);
      }
    }
    return;
  }
  if (objId == s->syncCallbackId && opcode == 0U) {
    s->syncDone = true;
    return;
  }
  if (opcode == 0U && objId != 0U) {
    if (objId == s->bufferIds[0]) {
      s->bufferBusy[0] = false;
      return;
    }
    if (objId == s->bufferIds[1]) {
      s->bufferBusy[1] = false;
      return;
    }
  }
  if (objId == s->xdgWmBaseId && opcode == 0U && payloadWords >= 1U) {
    uint32_t pong[3];
    MODULE_IFUNC(Graphics, Window, WaylandPackHeader)(
        pong, s->xdgWmBaseId, 3U, (uint16_t)sizeof(pong));
    pong[2] = payload[0];
    (void)MODULE_IFUNC(Graphics, Window, WaylandSendMsg)(s->fd, pong,
                                                         sizeof(pong), -1);
    return;
  }
  if (objId == s->xdgSurfaceId && opcode == 0U && payloadWords >= 1U) {
    uint32_t ack[3];
    MODULE_IFUNC(Graphics, Window, WaylandPackHeader)(
        ack, s->xdgSurfaceId, 4U, (uint16_t)sizeof(ack));
    ack[2] = payload[0];
    (void)MODULE_IFUNC(Graphics, Window, WaylandSendMsg)(s->fd, ack,
                                                         sizeof(ack), -1);
    s->configured = true;
    return;
  }
  if (objId == s->xdgToplevelId) {
    if (opcode == 0U && payloadWords >= 2U) {
      int32_t nw = (int32_t)payload[0];
      int32_t nh = (int32_t)payload[1];
      if (nw > 0 && nh > 0 && w &&
          ((uint32_t)nw != w->size.x || (uint32_t)nh != w->size.y)) {
        MODULE_TYPE(Graphics, WindowEvent) e = {0};
        e.type = MODULE_CONST(Graphics, WindowEventType, RESIZE);
        e.size.x = (uint32_t)nw;
        e.size.y = (uint32_t)nh;
        MODULE_IFUNC(Graphics, Window, WaylandPush)(s, e);
      }
    } else if (opcode == 1U) {
      MODULE_TYPE(Graphics, WindowEvent) e = {0};
      e.type = MODULE_CONST(Graphics, WindowEventType, CLOSE);
      MODULE_IFUNC(Graphics, Window, WaylandPush)(s, e);
    }
    return;
  }
  if (objId == s->seatId && opcode == 0U && payloadWords >= 1U) {
    uint32_t caps = payload[0];
    if ((caps & 1U) && !s->pointerId) {
      uint32_t msg[3];
      s->pointerId = s->nextId++;
      MODULE_IFUNC(Graphics, Window, WaylandPackHeader)(
          msg, s->seatId, 0U, (uint16_t)sizeof(msg));
      msg[2] = s->pointerId;
      (void)MODULE_IFUNC(Graphics, Window, WaylandSendMsg)(s->fd, msg,
                                                           sizeof(msg), -1);
    }
    if ((caps & 2U) && !s->keyboardId) {
      uint32_t msg[3];
      s->keyboardId = s->nextId++;
      MODULE_IFUNC(Graphics, Window, WaylandPackHeader)(
          msg, s->seatId, 1U, (uint16_t)sizeof(msg));
      msg[2] = s->keyboardId;
      (void)MODULE_IFUNC(Graphics, Window, WaylandSendMsg)(s->fd, msg,
                                                           sizeof(msg), -1);
    }
    return;
  }
  if (objId == s->pointerId) {
    MODULE_TYPE(Graphics, WindowEvent) e = {0};
    e.type = MODULE_CONST(Graphics, WindowEventType, INPUT);
    e.input.modifiers = s->modifiers;
    if (opcode == 2U && payloadWords >= 3U) {
      e.input.type = MODULE_NS(Input, EventType, MOUSE_POSITION);
      e.input.data.motion.x = (float)((int32_t)payload[1]) / 256.0f;
      e.input.data.motion.y = (float)((int32_t)payload[2]) / 256.0f;
      MODULE_IFUNC(Graphics, Window, WaylandPush)(s, e);
    } else if (opcode == 3U && payloadWords >= 4U) {
      uint32_t btn = payload[2];
      uint32_t st = payload[3];
      e.input.type = st ? MODULE_NS(Input, EventType, MOUSE_BUTTON_PRESS)
                        : MODULE_NS(Input, EventType, MOUSE_BUTTON_RELEASE);
      e.input.data.mouseButton =
          btn == 0x110U ? MODULE_NS(Input, MouseButton, LEFT)
                        : (btn == 0x111U ? MODULE_NS(Input, MouseButton, RIGHT)
                                         : MODULE_NS(Input, MouseButton, MIDDLE));
      MODULE_IFUNC(Graphics, Window, WaylandPush)(s, e);
    } else if (opcode == 4U && payloadWords >= 3U) {
      e.input.type = MODULE_NS(Input, EventType, MOUSE_SCROLL);
      e.input.data.motion.y = -(float)((int32_t)payload[2]) / 256.0f;
      MODULE_IFUNC(Graphics, Window, WaylandPush)(s, e);
    }
    return;
  }
  if (objId == s->keyboardId) {
    if (opcode == 3U && payloadWords >= 4U) {
      MODULE_TYPE(Graphics, WindowEvent) e = {0};
      e.type = MODULE_CONST(Graphics, WindowEventType, INPUT);
      e.input.modifiers = s->modifiers;
      e.input.type = payload[3] ? MODULE_NS(Input, EventType, KEY_PRESS)
                                : MODULE_NS(Input, EventType, KEY_RELEASE);
      e.input.data.key =
          MODULE_IFUNC(Graphics, Window, WaylandEvdevKey)(payload[2]);
      MODULE_IFUNC(Graphics, Window, WaylandPush)(s, e);
    } else if (opcode == 4U && payloadWords >= 5U) {
      uint32_t dep = payload[1];
      uint32_t m = 0U;
      if (dep & 1U) { m |= MODULE_CONST(Input, Modifier, SHIFT); }
      if (dep & 4U) { m |= MODULE_CONST(Input, Modifier, CONTROL); }
      if (dep & 8U) { m |= MODULE_CONST(Input, Modifier, ALT); }
      if (dep & 64U) { m |= MODULE_CONST(Input, Modifier, SUPER); }
      s->modifiers = m;
    }
  }
}

static inline OPSTATUS MODULE_IFUNC(Graphics, Window, WaylandDrainSocket)(
    MODULE_ITYPE(Graphics, WaylandState) *s, MODULE_TYPE(Graphics, Window) *w,
    int flags) {
  ssize_t n = recv(s->fd, s->rxBuf + s->rxLen, sizeof(s->rxBuf) - s->rxLen,
                   flags);
  if (n < 0) {
    if (errno == EAGAIN || errno == EWOULDBLOCK) {
      return STATUS_CONST(WOULD_BLOCK);
    }
    return STATUS_CONST(GENERIC_ERROR);
  }
  if (n == 0) {
    MODULE_TYPE(Graphics, WindowEvent) e = {0};
    e.type = MODULE_CONST(Graphics, WindowEventType, CLOSE);
    MODULE_IFUNC(Graphics, Window, WaylandPush)(s, e);
    return STATUS_CONST(SUCCESS);
  }
  s->rxLen += (size_t)n;
  while (s->rxLen >= 8U) {
    uint32_t hdr[2];
    uint16_t msgSize;
    uint16_t opcode;
    memcpy(hdr, s->rxBuf, 8U);
    msgSize = (uint16_t)(hdr[1] >> 16U);
    opcode = (uint16_t)(hdr[1] & 0xFFFFU);
    if (msgSize < 8U || msgSize > s->rxLen) {
      break;
    }
    {
      uint32_t words[256];
      size_t payloadBytes = (size_t)msgSize - 8U;
      size_t payloadWords = payloadBytes / 4U;
      if (payloadWords <= 256U) {
        if (payloadBytes > 0U) {
          memcpy(words, s->rxBuf + 8U, payloadBytes);
        }
        MODULE_IFUNC(Graphics, Window, WaylandHandleEvent)(
            s, w, hdr[0], opcode, words, payloadWords);
      }
    }
    if (s->rxLen > msgSize) {
      memmove(s->rxBuf, s->rxBuf + msgSize, s->rxLen - msgSize);
    }
    s->rxLen -= msgSize;
  }
  return STATUS_CONST(SUCCESS);
}

static inline OPSTATUS MODULE_IFUNC(Graphics, Window, WaylandRoundtrip)(
    MODULE_ITYPE(Graphics, WaylandState) *s, MODULE_TYPE(Graphics, Window) *w) {
  uint32_t syncMsg[3];
  s->syncCallbackId = s->nextId++;
  s->syncDone = false;
  MODULE_IFUNC(Graphics, Window, WaylandPackHeader)(
      syncMsg, 1U, 0U, (uint16_t)sizeof(syncMsg));
  syncMsg[2] = s->syncCallbackId;
  if (MODULE_IFUNC(Graphics, Window, WaylandSendMsg)(
          s->fd, syncMsg, sizeof(syncMsg), -1) != STATUS_CONST(SUCCESS)) {
    return STATUS_CONST(GENERIC_ERROR);
  }
  while (!s->syncDone) {
    OPSTATUS st =
        MODULE_IFUNC(Graphics, Window, WaylandDrainSocket)(s, w, 0);
    if (st != STATUS_CONST(SUCCESS)) {
      return st;
    }
  }
  return STATUS_CONST(SUCCESS);
}

static inline void MODULE_IFUNC(Graphics, Window, WaylandReleaseShm)(
    MODULE_ITYPE(Graphics, WaylandState) *s) {
  for (size_t i = 0U; i < 2U; ++i) {
    if (s->bufferIds[i]) {
      uint32_t msg[2];
      MODULE_IFUNC(Graphics, Window, WaylandPackHeader)(
          msg, s->bufferIds[i], 0U, (uint16_t)sizeof(msg));
      (void)MODULE_IFUNC(Graphics, Window, WaylandSendMsg)(s->fd, msg,
                                                           sizeof(msg), -1);
      s->bufferIds[i] = 0U;
    }
    s->bufferBusy[i] = false;
  }
  s->activeBuffer = 0U;
  if (s->shmPoolId) {
    uint32_t msg[2];
    MODULE_IFUNC(Graphics, Window, WaylandPackHeader)(
        msg, s->shmPoolId, 1U, (uint16_t)sizeof(msg));
    (void)MODULE_IFUNC(Graphics, Window, WaylandSendMsg)(s->fd, msg,
                                                         sizeof(msg), -1);
    s->shmPoolId = 0U;
  }
  if (s->shmPixels && s->shmBytes > 0U) {
    munmap(s->shmPixels, s->shmBytes);
    s->shmPixels = NULL;
    s->shmBytes = 0U;
  }
  s->shmWidth = 0U;
  s->shmHeight = 0U;
}

static inline void MODULE_IFUNC(Graphics, Window, WaylandRelease)(
    MODULE_ITYPE(Graphics, WaylandState) *s) {
  void *ptr;
  if (!s) {
    return;
  }
  if (s->fd >= 0) {
    MODULE_IFUNC(Graphics, Window, WaylandReleaseShm)(s);
    close(s->fd);
    s->fd = -1;
  }
  ptr = (void *)s;
  MODULE_FUNC(Memory, Alloc, Free)(&ptr);
}

static inline OPSTATUS MODULE_IFUNC(Graphics, Window, WaylandEnsureShm)(
    MODULE_ITYPE(Graphics, WaylandState) *s, uint32_t width, uint32_t height) {
  char path[256];
  const char *runtimeDir;
  int shmFd = -1;
  int written;
  size_t stride;
  size_t frameBytes;
  size_t totalBytes;
  void *mapped;
  uint32_t poolMsg[4];
  uint32_t bufMsg[8];

  if (s->shmPixels && s->shmWidth == width && s->shmHeight == height) {
    return STATUS_CONST(SUCCESS);
  }
  MODULE_IFUNC(Graphics, Window, WaylandReleaseShm)(s);
  if (width == 0U || height == 0U ||
      (uint64_t)width * 8U > (uint64_t)INT32_MAX / (uint64_t)height) {
    return STATUS_CONST(ARITHMETIC_OVERFLOW);
  }
  stride = (size_t)width * 4U;
  frameBytes = stride * (size_t)height;
  totalBytes = frameBytes * 2U;

  runtimeDir = getenv("XDG_RUNTIME_DIR");
  if (!runtimeDir || !runtimeDir[0]) {
    return STATUS_CONST(NOT_AVAILABLE);
  }
  written = snprintf(path, sizeof(path), "%s/cosmeron-wl-%lu-%lx-%u",
                     runtimeDir, (unsigned long)getpid(),
                     (unsigned long)(uintptr_t)s, s->nextId);
  if (written < 0 || (size_t)written >= sizeof(path)) {
    return STATUS_CONST(INSUFFICIENT_SPACE);
  }
  shmFd = open(path, O_RDWR | O_CREAT | O_EXCL | O_CLOEXEC | O_NOFOLLOW, 0600);
  if (shmFd < 0) {
    return STATUS_CONST(NOT_AVAILABLE);
  }
  unlink(path);
  if (ftruncate(shmFd, (off_t)totalBytes) != 0) {
    close(shmFd);
    return STATUS_CONST(GENERIC_ERROR);
  }
  mapped = mmap(NULL, totalBytes, PROT_READ | PROT_WRITE, MAP_SHARED, shmFd, 0);
  if (mapped == MAP_FAILED) {
    close(shmFd);
    return STATUS_CONST(OUT_OF_MEMORY);
  }
  s->shmPoolId = s->nextId++;
  MODULE_IFUNC(Graphics, Window, WaylandPackHeader)(
      poolMsg, s->shmId, 0U, (uint16_t)sizeof(poolMsg));
  poolMsg[2] = s->shmPoolId;
  poolMsg[3] = (uint32_t)totalBytes;
  if (MODULE_IFUNC(Graphics, Window, WaylandSendMsg)(
          s->fd, poolMsg, sizeof(poolMsg), shmFd) != STATUS_CONST(SUCCESS)) {
    close(shmFd);
    munmap(mapped, totalBytes);
    return STATUS_CONST(GENERIC_ERROR);
  }
  close(shmFd);

  for (size_t i = 0U; i < 2U; ++i) {
    s->bufferIds[i] = s->nextId++;
    MODULE_IFUNC(Graphics, Window, WaylandPackHeader)(
        bufMsg, s->shmPoolId, 0U, (uint16_t)sizeof(bufMsg));
    bufMsg[2] = s->bufferIds[i];
    bufMsg[3] = (uint32_t)(i * frameBytes);
    bufMsg[4] = width;
    bufMsg[5] = height;
    bufMsg[6] = (uint32_t)stride;
    bufMsg[7] = 1U; /* WL_SHM_FORMAT_XRGB8888 */
    if (MODULE_IFUNC(Graphics, Window, WaylandSendMsg)(
            s->fd, bufMsg, sizeof(bufMsg), -1) != STATUS_CONST(SUCCESS)) {
      munmap(mapped, totalBytes);
      return STATUS_CONST(GENERIC_ERROR);
    }
    s->bufferBusy[i] = false;
  }
  s->activeBuffer = 0U;
  s->shmPixels = (uint32_t *)mapped;
  s->shmBytes = totalBytes;
  s->shmWidth = width;
  s->shmHeight = height;
  return STATUS_CONST(SUCCESS);
}

static inline OPSTATUS MODULE_IFUNC(Graphics, Window, WaylandOpen)(
    MODULE_TYPE(Graphics, Window) *w, const char *title,
    MODULE_TYPED(Tuple, Dual, UInt32) size) {
  const char *runtimeDir = getenv("XDG_RUNTIME_DIR");
  const char *display = getenv("WAYLAND_DISPLAY");
  struct sockaddr_un addr = {0};
  MODULE_ITYPE(Graphics, WaylandState) *s;
  void *memory = NULL;
  OPSTATUS st;
  int sock;

  if (!runtimeDir || !runtimeDir[0]) {
    return STATUS_CONST(NOT_AVAILABLE);
  }
  if (!display || !display[0]) {
    display = "wayland-0";
  }
  if (strlen(runtimeDir) + 1U + strlen(display) + 1U > sizeof(addr.sun_path)) {
    return STATUS_CONST(INVALID_ARGUMENT);
  }
  sock = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
  if (sock < 0) {
    return STATUS_CONST(NOT_AVAILABLE);
  }
  addr.sun_family = AF_UNIX;
  snprintf(addr.sun_path, sizeof(addr.sun_path), "%s/%s", runtimeDir, display);
  if (connect(sock, (struct sockaddr *)&addr, sizeof(addr)) != 0) {
    close(sock);
    return STATUS_CONST(NOT_AVAILABLE);
  }

  st = MODULE_FUNC(Memory, Alloc, Bytes)(&memory, sizeof(*s));
  if (st != STATUS_CONST(SUCCESS)) {
    close(sock);
    return st;
  }
  s = (MODULE_ITYPE(Graphics, WaylandState) *)memory;
  memset(s, 0, sizeof(*s));
  s->fd = sock;
  s->nextId = 3U;

  /* wl_display.get_registry(new_id=2) */
  {
    uint32_t regMsg[3];
    MODULE_IFUNC(Graphics, Window, WaylandPackHeader)(
        regMsg, 1U, 1U, (uint16_t)sizeof(regMsg));
    regMsg[2] = 2U;
    st = MODULE_IFUNC(Graphics, Window, WaylandSendMsg)(s->fd, regMsg,
                                                        sizeof(regMsg), -1);
    if (st != STATUS_CONST(SUCCESS)) {
      MODULE_IFUNC(Graphics, Window, WaylandRelease)(s);
      return st;
    }
  }
  st = MODULE_IFUNC(Graphics, Window, WaylandRoundtrip)(s, w);
  if (st != STATUS_CONST(SUCCESS) || !s->compositorId || !s->shmId ||
      !s->xdgWmBaseId) {
    MODULE_IFUNC(Graphics, Window, WaylandRelease)(s);
    return STATUS_CONST(NOT_AVAILABLE);
  }

  /* Create wl_surface, xdg_surface, xdg_toplevel, set title, commit */
  {
    uint32_t msg[4];
    s->surfaceId = s->nextId++;
    MODULE_IFUNC(Graphics, Window, WaylandPackHeader)(
        msg, s->compositorId, 0U, 12U);
    msg[2] = s->surfaceId;
    (void)MODULE_IFUNC(Graphics, Window, WaylandSendMsg)(s->fd, msg, 12U, -1);

    s->xdgSurfaceId = s->nextId++;
    MODULE_IFUNC(Graphics, Window, WaylandPackHeader)(
        msg, s->xdgWmBaseId, 2U, 16U);
    msg[2] = s->xdgSurfaceId;
    msg[3] = s->surfaceId;
    (void)MODULE_IFUNC(Graphics, Window, WaylandSendMsg)(s->fd, msg, 16U, -1);

    s->xdgToplevelId = s->nextId++;
    MODULE_IFUNC(Graphics, Window, WaylandPackHeader)(
        msg, s->xdgSurfaceId, 1U, 12U);
    msg[2] = s->xdgToplevelId;
    (void)MODULE_IFUNC(Graphics, Window, WaylandSendMsg)(s->fd, msg, 12U, -1);

    {
      uint32_t titleMsg[64];
      size_t pos = 2U;
      if (strlen(title) < 200U) {
        pos += MODULE_IFUNC(Graphics, Window, WaylandPackStr)(titleMsg + pos,
                                                              title);
        MODULE_IFUNC(Graphics, Window, WaylandPackHeader)(
            titleMsg, s->xdgToplevelId, 2U, (uint16_t)(pos * 4U));
        (void)MODULE_IFUNC(Graphics, Window, WaylandSendMsg)(
            s->fd, titleMsg, pos * 4U, -1);
      }
    }

    MODULE_IFUNC(Graphics, Window, WaylandPackHeader)(
        msg, s->surfaceId, 6U, 8U); /* wl_surface.commit */
    (void)MODULE_IFUNC(Graphics, Window, WaylandSendMsg)(s->fd, msg, 8U, -1);
  }

  st = MODULE_IFUNC(Graphics, Window, WaylandRoundtrip)(s, w);
  if (st != STATUS_CONST(SUCCESS)) {
    MODULE_IFUNC(Graphics, Window, WaylandRelease)(s);
    return st;
  }

  (void)size;
  w->native = s;
  w->backend = MODULE_CONST(Graphics, WindowBackend, WAYLAND);
  return STATUS_CONST(SUCCESS);
}

static inline OPSTATUS MODULE_IFUNC(Graphics, Window, WaylandPoll)(
    MODULE_TYPE(Graphics, Window) *w,
    MODULE_TYPE(Graphics, WindowEvent) *out) {
  MODULE_ITYPE(Graphics, WaylandState) *s =
      (MODULE_ITYPE(Graphics, WaylandState) *)w->native;
  size_t cap = (size_t)MODULE_CONST(Graphics, WindowLimit, EVENT_CAPACITY);
  if (!s->count) {
    OPSTATUS st = MODULE_IFUNC(Graphics, Window, WaylandDrainSocket)(
        s, w, MSG_DONTWAIT);
    if (st != STATUS_CONST(SUCCESS) && st != STATUS_CONST(WOULD_BLOCK)) {
      return st;
    }
  }
  if (!s->count) {
    return STATUS_CONST(WOULD_BLOCK);
  }
  *out = s->events[s->head];
  s->head = (s->head + 1U) % cap;
  --s->count;
  return STATUS_CONST(SUCCESS);
}

static inline OPSTATUS MODULE_IFUNC(Graphics, Window, WaylandPresent)(
    MODULE_TYPE(Graphics, Window) *w,
    const MODULE_TYPE(Graphics, Canvas) *canvas) {
  MODULE_ITYPE(Graphics, WaylandState) *s =
      (MODULE_ITYPE(Graphics, WaylandState) *)w->native;
  OPSTATUS st = MODULE_IFUNC(Graphics, Window, WaylandEnsureShm)(
      s, canvas->size.x, canvas->size.y);
  uint32_t idx;
  uint32_t *dstPixels;
  uint32_t attachMsg[5];
  uint32_t damageMsg[6];
  uint32_t commitMsg[2];
  if (st != STATUS_CONST(SUCCESS)) {
    return st;
  }
  st = MODULE_IFUNC(Graphics, Window, WaylandDrainSocket)(s, w, MSG_DONTWAIT);
  if (st != STATUS_CONST(SUCCESS) && st != STATUS_CONST(WOULD_BLOCK)) {
    return st;
  }
  if (!s->bufferBusy[0]) {
    idx = 0U;
  } else if (!s->bufferBusy[1]) {
    idx = 1U;
  } else {
    idx = s->activeBuffer ^ 1U;
  }
  dstPixels = s->shmPixels +
              (size_t)idx * ((size_t)canvas->size.x * (size_t)canvas->size.y);
  for (uint32_t y = 0U; y < canvas->size.y; ++y) {
    memcpy(dstPixels + (size_t)y * (size_t)canvas->size.x,
           canvas->pixels + (size_t)y * canvas->stride,
           (size_t)canvas->size.x * sizeof(uint32_t));
  }
  MODULE_IFUNC(Graphics, Window, WaylandPackHeader)(
      attachMsg, s->surfaceId, 1U, (uint16_t)sizeof(attachMsg));
  attachMsg[2] = s->bufferIds[idx];
  attachMsg[3] = 0U;
  attachMsg[4] = 0U;
  st = MODULE_IFUNC(Graphics, Window, WaylandSendMsg)(
      s->fd, attachMsg, sizeof(attachMsg), -1);
  if (st != STATUS_CONST(SUCCESS)) {
    return st;
  }
  s->bufferBusy[idx] = true;
  s->activeBuffer = idx;
  MODULE_IFUNC(Graphics, Window, WaylandPackHeader)(
      damageMsg, s->surfaceId, 2U, (uint16_t)sizeof(damageMsg));
  damageMsg[2] = 0U;
  damageMsg[3] = 0U;
  damageMsg[4] = canvas->size.x;
  damageMsg[5] = canvas->size.y;
  st = MODULE_IFUNC(Graphics, Window, WaylandSendMsg)(
      s->fd, damageMsg, sizeof(damageMsg), -1);
  if (st != STATUS_CONST(SUCCESS)) {
    return st;
  }
  MODULE_IFUNC(Graphics, Window, WaylandPackHeader)(
      commitMsg, s->surfaceId, 6U, (uint16_t)sizeof(commitMsg));
  return MODULE_IFUNC(Graphics, Window, WaylandSendMsg)(
      s->fd, commitMsg, sizeof(commitMsg), -1);
}

static inline void MODULE_IFUNC(Graphics, Window, WaylandClose)(
    MODULE_TYPE(Graphics, Window) *w) {
  MODULE_IFUNC(Graphics, Window, WaylandRelease)(
      (MODULE_ITYPE(Graphics, WaylandState) *)w->native);
}

#define COSMERON_MACRO_INTERNAL_WINDOW_HAS_WAYLAND 1

#endif /* (OS_LINUX || OS_BSD) && !OS_ANDROID && !OS_OHOS */
