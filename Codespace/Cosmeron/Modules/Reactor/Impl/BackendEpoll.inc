#pragma once

#include <errno.h>
#include <sys/epoll.h>
#include <sys/eventfd.h>
#include <unistd.h>

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Reactor,
    ISTRUCT(BackendState,
        FIELDS(
            int epollFd;
            int wakeFd;
        )
    )
));

static uint32_t NS(Reactor, Backend, Internal, ToEpollEvents)(
    uint32_t interests) {
  uint32_t ev = 0U;
  if ((interests & (uint32_t)CNS(Reactor, Interest, READ)) != 0U) {
    ev |= (uint32_t)EPOLLIN;
  }
  if ((interests & (uint32_t)CNS(Reactor, Interest, WRITE)) != 0U) {
    ev |= (uint32_t)EPOLLOUT;
  }
  if ((interests & (uint32_t)CNS(Reactor, Interest, ONESHOT)) != 0U) {
    ev |= (uint32_t)EPOLLONESHOT;
  }
  return ev;
}

static uint32_t NS(Reactor, Backend, Internal, FromEpollEvents)(
    uint32_t epEvents) {
  uint32_t out = 0U;
  if ((epEvents & (uint32_t)EPOLLIN) != 0U) {
    out |= (uint32_t)CNS(Reactor, Interest, READ);
  }
  if ((epEvents & (uint32_t)EPOLLOUT) != 0U) {
    out |= (uint32_t)CNS(Reactor, Interest, WRITE);
  }
  if ((epEvents & (uint32_t)EPOLLERR) != 0U) {
    out |= (uint32_t)CNS(Reactor, Interest, ERROR);
  }
  if ((epEvents & (uint32_t)(EPOLLHUP | EPOLLRDHUP)) != 0U) {
    out |= (uint32_t)CNS(Reactor, Interest, HANGUP);
  }
  return out;
}

static MODULE_ENUM(Reactor, BackendKind) NS(Reactor, Backend, Internal, Kind)(
    void) {
  return CNS(Reactor, BackendKind, EPOLL);
}

static intptr_t NS(Reactor, Backend, Internal, GetWakeHandle)(
    const MODULE_ITYPE(Reactor, BackendState) *b) {
  return (intptr_t)b->wakeFd;
}

static OPSTATUS NS(Reactor, Backend, Internal, Init)(
    MODULE_ITYPE(Reactor, BackendState) *b) {
  b->epollFd = -1;
  b->wakeFd = -1;

  int epFd = epoll_create1(EPOLL_CLOEXEC);
  if (epFd < 0) {
    return STATUS_CONST(GENERIC_ERROR);
  }
  int wFd = eventfd(0U, EFD_NONBLOCK | EFD_CLOEXEC);
  if (wFd < 0) {
    close(epFd);
    return STATUS_CONST(GENERIC_ERROR);
  }

  struct epoll_event ev;
  memset(&ev, 0, sizeof(ev));
  ev.events = (uint32_t)EPOLLIN;
  ev.data.u64 = 0U; /* token 0 is reserved for wakeup */
  if (epoll_ctl(epFd, EPOLL_CTL_ADD, wFd, &ev) != 0) {
    close(wFd);
    close(epFd);
    return STATUS_CONST(GENERIC_ERROR);
  }

  b->epollFd = epFd;
  b->wakeFd = wFd;
  return STATUS_CONST(SUCCESS);
}

static void NS(Reactor, Backend, Internal, Destroy)(
    MODULE_ITYPE(Reactor, BackendState) *b) {
  if (b->wakeFd >= 0) {
    close(b->wakeFd);
    b->wakeFd = -1;
  }
  if (b->epollFd >= 0) {
    close(b->epollFd);
    b->epollFd = -1;
  }
}

static OPSTATUS NS(Reactor, Backend, Internal, Add)(
    MODULE_ITYPE(Reactor, BackendState) *b,
    intptr_t handle, uint64_t token, uint32_t interests) {
  struct epoll_event ev;
  memset(&ev, 0, sizeof(ev));
  ev.events = NS(Reactor, Backend, Internal, ToEpollEvents)(interests);
  ev.data.u64 = token;
  if (epoll_ctl(b->epollFd, EPOLL_CTL_ADD, (int)handle, &ev) != 0) {
    return STATUS_CONST(GENERIC_ERROR);
  }
  return STATUS_CONST(SUCCESS);
}

static OPSTATUS NS(Reactor, Backend, Internal, Modify)(
    MODULE_ITYPE(Reactor, BackendState) *b,
    intptr_t handle, uint64_t token, uint32_t interests) {
  struct epoll_event ev;
  memset(&ev, 0, sizeof(ev));
  ev.events = NS(Reactor, Backend, Internal, ToEpollEvents)(interests);
  ev.data.u64 = token;
  if (epoll_ctl(b->epollFd, EPOLL_CTL_MOD, (int)handle, &ev) != 0) {
    return STATUS_CONST(GENERIC_ERROR);
  }
  return STATUS_CONST(SUCCESS);
}

static OPSTATUS NS(Reactor, Backend, Internal, Remove)(
    MODULE_ITYPE(Reactor, BackendState) *b, intptr_t handle) {
  if (epoll_ctl(b->epollFd, EPOLL_CTL_DEL, (int)handle, NULL) != 0) {
    if (errno == ENOENT || errno == EBADF) {
      return STATUS_CONST(SUCCESS);
    }
    return STATUS_CONST(GENERIC_ERROR);
  }
  return STATUS_CONST(SUCCESS);
}

static OPSTATUS NS(Reactor, Backend, Internal, Wake)(
    const MODULE_TYPE(Reactor, Waker) *waker) {
  if (waker == NULL || !waker->valid || waker->wakeHandle < 0) {
    return STATUS_CONST(INVALID_ARGUMENT);
  }
  uint64_t one = 1U;
  ssize_t n = write((int)waker->wakeHandle, &one, sizeof(one));
  if (n < 0 && errno != EAGAIN && errno != EWOULDBLOCK) {
    return STATUS_CONST(GENERIC_ERROR);
  }
  return STATUS_CONST(SUCCESS);
}

static void NS(Reactor, Backend, Internal, DrainWake)(
    MODULE_ITYPE(Reactor, BackendState) *b) {
  uint64_t val = 0U;
  while (read(b->wakeFd, &val, sizeof(val)) > 0) {
    /* drain */
  }
}

static OPSTATUS NS(Reactor, Backend, Internal, Wait)(
    MODULE_ITYPE(Reactor, BackendState) *b,
    const MODULE_ITYPE(Reactor, IOSlot) *slots, size_t slotCount,
    int32_t timeoutMs,
    MODULE_ITYPE(Reactor, BackendReady) *outReady, size_t maxReady,
    size_t *outCount) {
  (void)slots;
  (void)slotCount;
  struct epoll_event evs[CNS(Reactor, Internal, MAX_EVENTS_BATCH)];
  int cap = (int)(maxReady < (size_t)CNS(Reactor, Internal, MAX_EVENTS_BATCH)
                      ? maxReady
                      : (size_t)CNS(Reactor, Internal, MAX_EVENTS_BATCH));
  int n = epoll_wait(b->epollFd, evs, cap, (int)timeoutMs);
  if (n < 0) {
    if (errno == EINTR) {
      *outCount = 0U;
      return STATUS_CONST(SUCCESS);
    }
    return STATUS_CONST(GENERIC_ERROR);
  }
  size_t count = 0U;
  for (int i = 0; i < n; ++i) {
    outReady[count].token = evs[i].data.u64;
    outReady[count].handle = -1;
    outReady[count].isWakeup = (evs[i].data.u64 == 0U);
    outReady[count].events =
        NS(Reactor, Backend, Internal, FromEpollEvents)(evs[i].events);
    count++;
  }
  *outCount = count;
  return STATUS_CONST(SUCCESS);
}

/* EOF */
