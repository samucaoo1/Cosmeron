#pragma once

#include <winsock2.h>
#include <ws2tcpip.h>

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Reactor,
    ISTRUCT(BackendState,
        FIELDS(
            SOCKET wakeRecv;
            SOCKET wakeSend;
            struct sockaddr_in wakeAddr;
        )
    )
));

static MODULE_ENUM(Reactor, BackendKind) NS(Reactor, Backend, Internal, Kind)(
    void) {
  return CNS(Reactor, BackendKind, WSAPOLL);
}

static intptr_t NS(Reactor, Backend, Internal, GetWakeHandle)(
    const MODULE_ITYPE(Reactor, BackendState) *b) {
  return (intptr_t)b->wakeSend;
}

static OPSTATUS NS(Reactor, Backend, Internal, Init)(
    MODULE_ITYPE(Reactor, BackendState) *b) {
  b->wakeRecv = INVALID_SOCKET;
  b->wakeSend = INVALID_SOCKET;
  WSADATA wsa;
  (void)WSAStartup(MAKEWORD(2, 2), &wsa);

  SOCKET r = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
  if (r == INVALID_SOCKET) {
    return STATUS_CONST(GENERIC_ERROR);
  }
  struct sockaddr_in addr;
  memset(&addr, 0, sizeof(addr));
  addr.sin_family = AF_INET;
  addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  addr.sin_port = 0;
  if (bind(r, (struct sockaddr *)&addr, sizeof(addr)) != 0) {
    closesocket(r);
    return STATUS_CONST(GENERIC_ERROR);
  }
  int addrLen = (int)sizeof(addr);
  if (getsockname(r, (struct sockaddr *)&addr, &addrLen) != 0) {
    closesocket(r);
    return STATUS_CONST(GENERIC_ERROR);
  }
  u_long nonblock = 1;
  (void)ioctlsocket(r, FIONBIO, &nonblock);

  SOCKET s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
  if (s == INVALID_SOCKET ||
      connect(s, (struct sockaddr *)&addr, sizeof(addr)) != 0) {
    if (s != INVALID_SOCKET) {
      closesocket(s);
    }
    closesocket(r);
    return STATUS_CONST(GENERIC_ERROR);
  }
  (void)ioctlsocket(s, FIONBIO, &nonblock);

  b->wakeRecv = r;
  b->wakeSend = s;
  b->wakeAddr = addr;
  return STATUS_CONST(SUCCESS);
}

static void NS(Reactor, Backend, Internal, Destroy)(
    MODULE_ITYPE(Reactor, BackendState) *b) {
  if (b->wakeSend != INVALID_SOCKET) {
    closesocket(b->wakeSend);
    b->wakeSend = INVALID_SOCKET;
  }
  if (b->wakeRecv != INVALID_SOCKET) {
    closesocket(b->wakeRecv);
    b->wakeRecv = INVALID_SOCKET;
  }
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
  if (waker == NULL || !waker->valid) {
    return STATUS_CONST(INVALID_ARGUMENT);
  }
  char byte = 1;
  (void)send((SOCKET)waker->wakeHandle, &byte, 1, 0);
  return STATUS_CONST(SUCCESS);
}

static void NS(Reactor, Backend, Internal, DrainWake)(
    MODULE_ITYPE(Reactor, BackendState) *b) {
  char buf[CNS(Reactor, Internal, WAKEUP_DRAIN_BUF)];
  while (recv(b->wakeRecv, buf, (int)sizeof(buf), 0) > 0) {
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
  if (MODULE_FUNC(Memory, Alloc, Array)(&pmem, pfdCount, sizeof(WSAPOLLFD)) !=
          STATUS_CONST(SUCCESS) ||
      MODULE_FUNC(Memory, Alloc, Array)(&tmem, pfdCount, sizeof(uint64_t)) !=
          STATUS_CONST(SUCCESS)) {
    (void)MODULE_FUNC(Memory, Alloc, Free)(&pmem);
    (void)MODULE_FUNC(Memory, Alloc, Free)(&tmem);
    return STATUS_CONST(OUT_OF_MEMORY);
  }
  WSAPOLLFD *pfds = (WSAPOLLFD *)pmem;
  uint64_t *tokens = (uint64_t *)tmem;
  pfds[0].fd = b->wakeRecv;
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
    pfds[idx].fd = (SOCKET)slots[i].handle;
    pfds[idx].events = ev;
    pfds[idx].revents = 0;
    tokens[idx] = slots[i].token;
    idx++;
  }

  int n = WSAPoll(pfds, (ULONG)pfdCount, (INT)timeoutMs);
  if (n < 0) {
    (void)MODULE_FUNC(Memory, Alloc, Free)(&pmem);
    (void)MODULE_FUNC(Memory, Alloc, Free)(&tmem);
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
