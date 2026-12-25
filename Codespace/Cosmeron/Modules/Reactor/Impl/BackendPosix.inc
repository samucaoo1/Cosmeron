#pragma once

#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <unistd.h>

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Reactor,
    ISTRUCT(BackendState,
        FIELDS(
            int wakePipe[2];
        )
    )
));

static MODULE_ENUM(Reactor, BackendKind) NS(Reactor, Backend, Internal, Kind)(
    void) {
  return CNS(Reactor, BackendKind, POLL);
}

static intptr_t NS(Reactor, Backend, Internal, GetWakeHandle)(
    const MODULE_ITYPE(Reactor, BackendState) *b) {
  return (intptr_t)b->wakePipe[1];
}

static OPSTATUS NS(Reactor, Backend, Internal, Init)(
    MODULE_ITYPE(Reactor, BackendState) *b) {
  b->wakePipe[0] = -1;
  b->wakePipe[1] = -1;
  if (pipe(b->wakePipe) != 0) {
    return STATUS_CONST(GENERIC_ERROR);
  }
  for (int i = 0; i < 2; ++i) {
    int flags = fcntl(b->wakePipe[i], F_GETFL, 0);
    if (flags >= 0) {
      (void)fcntl(b->wakePipe[i], F_SETFL, flags | O_NONBLOCK);
    }
    int fdFlags = fcntl(b->wakePipe[i], F_GETFD, 0);
    if (fdFlags >= 0) {
      (void)fcntl(b->wakePipe[i], F_SETFD, fdFlags | FD_CLOEXEC);
    }
  }
  return STATUS_CONST(SUCCESS);
}

static void NS(Reactor, Backend, Internal, Destroy)(
    MODULE_ITYPE(Reactor, BackendState) *b) {
  if (b->wakePipe[0] >= 0) {
    close(b->wakePipe[0]);
    b->wakePipe[0] = -1;
  }
  if (b->wakePipe[1] >= 0) {
    close(b->wakePipe[1]);
    b->wakePipe[1] = -1;
  }
}

static OPSTATUS NS(Reactor, Backend, Internal, Add)(
    MODULE_ITYPE(Reactor, BackendState) *b,
    intptr_t handle, uint64_t token, uint32_t interests) {
  (void)b;
  (void)handle;
  (void)token;
  (void)interests;
  return STATUS_CONST(SUCCESS);
}

static OPSTATUS NS(Reactor, Backend, Internal, Modify)(
    MODULE_ITYPE(Reactor, BackendState) *b,
    intptr_t handle, uint64_t token, uint32_t interests) {
  (void)b;
  (void)handle;
  (void)token;
  (void)interests;
  return STATUS_CONST(SUCCESS);
}

static OPSTATUS NS(Reactor, Backend, Internal, Remove)(
    MODULE_ITYPE(Reactor, BackendState) *b, intptr_t handle) {
  (void)b;
  (void)handle;
  return STATUS_CONST(SUCCESS);
}

static OPSTATUS NS(Reactor, Backend, Internal, Wake)(
    const MODULE_TYPE(Reactor, Waker) *waker) {
  if (waker == NULL || !waker->valid || waker->wakeHandle < 0) {
    return STATUS_CONST(INVALID_ARGUMENT);
  }
  unsigned char byte = 1U;
  ssize_t n = write((int)waker->wakeHandle, &byte, 1U);
  if (n < 0 && errno != EAGAIN && errno != EWOULDBLOCK) {
    return STATUS_CONST(GENERIC_ERROR);
  }
  return STATUS_CONST(SUCCESS);
}

static void NS(Reactor, Backend, Internal, DrainWake)(
    MODULE_ITYPE(Reactor, BackendState) *b) {
  unsigned char buf[CNS(Reactor, Internal, WAKEUP_DRAIN_BUF)];
  while (read(b->wakePipe[0], buf, sizeof(buf)) > 0) {
    /* drain */
  }
}

static OPSTATUS NS(Reactor, Backend, Internal, Wait)(
    MODULE_ITYPE(Reactor, BackendState) *b,
    const MODULE_ITYPE(Reactor, IOSlot) *slots, size_t slotCount,
    int32_t timeoutMs,
    MODULE_ITYPE(Reactor, BackendReady) *outReady, size_t maxReady,
    size_t *outCount) {
  size_t activeCount = 0U;
  for (size_t i = 0U; i < slotCount; ++i) {
    if (slots[i].active && !slots[i].pendingRemove) {
      activeCount++;
    }
  }
  size_t pfdCount = 1U + activeCount;
  void *pmem = NULL;
  void *tmem = NULL;
  if (MODULE_FUNC(Memory, Alloc, Array)(&pmem, pfdCount, sizeof(struct pollfd)) !=
          STATUS_CONST(SUCCESS) ||
      MODULE_FUNC(Memory, Alloc, Array)(&tmem, pfdCount, sizeof(uint64_t)) !=
          STATUS_CONST(SUCCESS)) {
    (void)MODULE_FUNC(Memory, Alloc, Free)(&pmem);
    (void)MODULE_FUNC(Memory, Alloc, Free)(&tmem);
    return STATUS_CONST(OUT_OF_MEMORY);
  }
  struct pollfd *pfds = (struct pollfd *)pmem;
  uint64_t *tokens = (uint64_t *)tmem;

  pfds[0].fd = b->wakePipe[0];
  pfds[0].events = POLLIN;
  pfds[0].revents = 0;
  tokens[0] = 0U;

  size_t idx = 1U;
  for (size_t i = 0U; i < slotCount; ++i) {
    if (!slots[i].active || slots[i].pendingRemove) {
      continue;
    }
    short ev = 0;
    if ((slots[i].interests & (uint32_t)CNS(Reactor, Interest, READ)) != 0U) {
      ev |= POLLIN;
    }
    if ((slots[i].interests & (uint32_t)CNS(Reactor, Interest, WRITE)) != 0U) {
      ev |= POLLOUT;
    }
    pfds[idx].fd = (int)slots[i].handle;
    pfds[idx].events = ev;
    pfds[idx].revents = 0;
    tokens[idx] = slots[i].token;
    idx++;
  }

  int n = poll(pfds, (nfds_t)pfdCount, (int)timeoutMs);
  if (n < 0) {
    (void)MODULE_FUNC(Memory, Alloc, Free)(&pmem);
    (void)MODULE_FUNC(Memory, Alloc, Free)(&tmem);
    if (errno == EINTR) {
      *outCount = 0U;
      return STATUS_CONST(SUCCESS);
    }
    return STATUS_CONST(GENERIC_ERROR);
  }

  size_t count = 0U;
  for (size_t i = 0U; i < pfdCount && count < maxReady; ++i) {
    if (pfds[i].revents == 0) {
      continue;
    }
    uint32_t mask = 0U;
    if ((pfds[i].revents & POLLIN) != 0) {
      mask |= (uint32_t)CNS(Reactor, Interest, READ);
    }
    if ((pfds[i].revents & POLLOUT) != 0) {
      mask |= (uint32_t)CNS(Reactor, Interest, WRITE);
    }
    if ((pfds[i].revents & POLLERR) != 0) {
      mask |= (uint32_t)CNS(Reactor, Interest, ERROR);
    }
    if ((pfds[i].revents & (POLLHUP | POLLNVAL)) != 0) {
      mask |= (uint32_t)CNS(Reactor, Interest, HANGUP);
    }
    outReady[count].isWakeup = (i == 0U);
    outReady[count].token = tokens[i];
    outReady[count].handle = (intptr_t)pfds[i].fd;
    outReady[count].events = mask;
    count++;
  }

  (void)MODULE_FUNC(Memory, Alloc, Free)(&pmem);
  (void)MODULE_FUNC(Memory, Alloc, Free)(&tmem);
  *outCount = count;
  return STATUS_CONST(SUCCESS);
}

/* EOF */
