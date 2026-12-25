#pragma once

#include <errno.h>
#include <sys/event.h>
#include <sys/time.h>
#include <unistd.h>

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Reactor,
    ISTRUCT(BackendState,
        FIELDS(
            int kqFd;
        )
    )
));

static MODULE_ENUM(Reactor, BackendKind) NS(Reactor, Backend, Internal, Kind)(
    void) {
  return CNS(Reactor, BackendKind, KQUEUE);
}

static intptr_t NS(Reactor, Backend, Internal, GetWakeHandle)(
    const MODULE_ITYPE(Reactor, BackendState) *b) {
  return (intptr_t)b->kqFd;
}

static OPSTATUS NS(Reactor, Backend, Internal, Init)(
    MODULE_ITYPE(Reactor, BackendState) *b) {
  b->kqFd = kqueue();
  if (b->kqFd < 0) {
    return STATUS_CONST(GENERIC_ERROR);
  }
  struct kevent kev;
  EV_SET(&kev, 1U, EVFILT_USER, EV_ADD | EV_CLEAR, 0U, 0, NULL);
  if (kevent(b->kqFd, &kev, 1, NULL, 0, NULL) != 0) {
    close(b->kqFd);
    b->kqFd = -1;
    return STATUS_CONST(GENERIC_ERROR);
  }
  return STATUS_CONST(SUCCESS);
}

static void NS(Reactor, Backend, Internal, Destroy)(
    MODULE_ITYPE(Reactor, BackendState) *b) {
  if (b->kqFd >= 0) {
    close(b->kqFd);
    b->kqFd = -1;
  }
}

static OPSTATUS NS(Reactor, Backend, Internal, Add)(
    MODULE_ITYPE(Reactor, BackendState) *b,
    intptr_t handle, uint64_t token, uint32_t interests) {
  unsigned short flags = EV_ADD | EV_ENABLE;
  if ((interests & (uint32_t)CNS(Reactor, Interest, ONESHOT)) != 0U) {
    flags |= EV_ONESHOT;
  }
  struct kevent chg[2];
  int nchg = 0;
  if ((interests & (uint32_t)CNS(Reactor, Interest, READ)) != 0U) {
    EV_SET(&chg[nchg++], (uintptr_t)handle, EVFILT_READ, flags, 0U, 0,
           (void *)(uintptr_t)token);
  }
  if ((interests & (uint32_t)CNS(Reactor, Interest, WRITE)) != 0U) {
    EV_SET(&chg[nchg++], (uintptr_t)handle, EVFILT_WRITE, flags, 0U, 0,
           (void *)(uintptr_t)token);
  }
  if (nchg > 0 && kevent(b->kqFd, chg, nchg, NULL, 0, NULL) != 0) {
    return STATUS_CONST(GENERIC_ERROR);
  }
  return STATUS_CONST(SUCCESS);
}

static OPSTATUS NS(Reactor, Backend, Internal, Remove)(
    MODULE_ITYPE(Reactor, BackendState) *b, intptr_t handle) {
  struct kevent chg[2];
  EV_SET(&chg[0], (uintptr_t)handle, EVFILT_READ, EV_DELETE, 0U, 0, NULL);
  EV_SET(&chg[1], (uintptr_t)handle, EVFILT_WRITE, EV_DELETE, 0U, 0, NULL);
  (void)kevent(b->kqFd, chg, 2, NULL, 0, NULL);
  return STATUS_CONST(SUCCESS);
}

static OPSTATUS NS(Reactor, Backend, Internal, Modify)(
    MODULE_ITYPE(Reactor, BackendState) *b,
    intptr_t handle, uint64_t token, uint32_t interests) {
  (void)NS(Reactor, Backend, Internal, Remove)(b, handle);
  return NS(Reactor, Backend, Internal, Add)(b, handle, token, interests);
}

static OPSTATUS NS(Reactor, Backend, Internal, Wake)(
    const MODULE_TYPE(Reactor, Waker) *waker) {
  if (waker == NULL || !waker->valid || waker->wakeHandle < 0) {
    return STATUS_CONST(INVALID_ARGUMENT);
  }
  struct kevent kev;
  EV_SET(&kev, 1U, EVFILT_USER, 0U, NOTE_TRIGGER, 0, NULL);
  if (kevent((int)waker->wakeHandle, &kev, 1, NULL, 0, NULL) != 0) {
    return STATUS_CONST(GENERIC_ERROR);
  }
  return STATUS_CONST(SUCCESS);
}

static void NS(Reactor, Backend, Internal, DrainWake)(
    MODULE_ITYPE(Reactor, BackendState) *b) {
  (void)b;
}

static OPSTATUS NS(Reactor, Backend, Internal, Wait)(
    MODULE_ITYPE(Reactor, BackendState) *b,
    const MODULE_ITYPE(Reactor, IOSlot) *slots, size_t slotCount,
    int32_t timeoutMs,
    MODULE_ITYPE(Reactor, BackendReady) *outReady, size_t maxReady,
    size_t *outCount) {
  (void)slots;
  (void)slotCount;
  struct kevent evs[CNS(Reactor, Internal, MAX_EVENTS_BATCH)];
  int cap = (int)(maxReady < (size_t)CNS(Reactor, Internal, MAX_EVENTS_BATCH)
                      ? maxReady
                      : (size_t)CNS(Reactor, Internal, MAX_EVENTS_BATCH));
  struct timespec ts;
  struct timespec *tsp = NULL;
  if (timeoutMs >= 0) {
    ts.tv_sec = timeoutMs / 1000;
    ts.tv_nsec = (long)(timeoutMs % 1000) * 1000000L;
    tsp = &ts;
  }
  int n = kevent(b->kqFd, NULL, 0, evs, cap, tsp);
  if (n < 0) {
    if (errno == EINTR) {
      *outCount = 0U;
      return STATUS_CONST(SUCCESS);
    }
    return STATUS_CONST(GENERIC_ERROR);
  }
  size_t count = 0U;
  for (int i = 0; i < n; ++i) {
    if (evs[i].filter == EVFILT_USER) {
      outReady[count].isWakeup = true;
      outReady[count].token = 0U;
      outReady[count].handle = -1;
      outReady[count].events = (uint32_t)CNS(Reactor, Interest, READ);
      count++;
      continue;
    }
    uint32_t mask = 0U;
    if (evs[i].filter == EVFILT_READ) {
      mask |= (uint32_t)CNS(Reactor, Interest, READ);
    } else if (evs[i].filter == EVFILT_WRITE) {
      mask |= (uint32_t)CNS(Reactor, Interest, WRITE);
    }
    if ((evs[i].flags & EV_EOF) != 0U) {
      mask |= (uint32_t)CNS(Reactor, Interest, HANGUP);
    }
    if ((evs[i].flags & EV_ERROR) != 0U) {
      mask |= (uint32_t)CNS(Reactor, Interest, ERROR);
    }
    outReady[count].isWakeup = false;
    outReady[count].token = (uint64_t)(uintptr_t)evs[i].udata;
    outReady[count].handle = (intptr_t)evs[i].ident;
    outReady[count].events = mask;
    count++;
  }
  *outCount = count;
  return STATUS_CONST(SUCCESS);
}

/* EOF */
