/* ========================================================================== */
/* Internal Shared Infrastructure: Array-based Poll Backends (POSIX & Win32)  */
/* Expects:                                                                   */
/*   COSMERON_MACRO_INTERNAL_NETWORK_POLL_ENTRY                               */
/*   COSMERON_MACRO_INTERNAL_NETWORK_POLL_READ_MASK                           */
/*   COSMERON_MACRO_INTERNAL_NETWORK_POLL_WRITE_MASK                          */
/*   MODULE_IFUNC(Network, Poller, InvokePollArray)                           */
/* ========================================================================== */

static inline void MODULE_IFUNC(Network, Poller, UnregisterNative)(
    MODULE_TYPE(Network, Poller) *poller,
    MODULE_TYPE(Network, PollRegistration) *reg) {
  (void)poller;
  (void)reg;
}

static inline size_t MODULE_IFUNC(Network, Poller, AppendPollEntry)(
    COSMERON_MACRO_INTERNAL_NETWORK_POLL_ENTRY *descriptors,
    size_t *registrationIndices, bool *detectClose, size_t count,
    MODULE_ITYPE(Network, SocketHandle) handle, size_t registrationIndex,
    uint32_t interests, bool closeDetection) {
  if (handle == COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_INVALID) {
    return count;
  }
  descriptors[count].fd = handle;
  descriptors[count].events = MODULE_IFUNC(Network, Poller, NativePollMask)(
      interests, COSMERON_MACRO_INTERNAL_NETWORK_POLL_READ_MASK,
      COSMERON_MACRO_INTERNAL_NETWORK_POLL_WRITE_MASK);
  descriptors[count].revents = 0;
  registrationIndices[count] = registrationIndex;
  detectClose[count] = closeDetection;
  return count + 1U;
}

static inline OPSTATUS MODULE_IFUNC(Network, Poller, WaitNative)(
    MODULE_TYPE(Network, Poller) *poller,
    MODULE_TYPED(Array, Vector, NetworkPollEvent) *events,
    MODULE_TYPE(Chrono, Span) timeout, bool hasTimeout,
    MODULE_ENUM(Network, Error) *outError) {
  COSMERON_MACRO_INTERNAL_NETWORK_POLL_ENTRY *descriptors;
  size_t *registrationIndices;
  bool *detectClose;
  uint32_t *flags;
  size_t capacity = 0U;
  size_t count = 0U;
  int readyCount = 0;
  OPSTATUS status = MODULE_IFUNC(Network, Poller, PrepareWait)(
      poller, events, 2U, false,
      sizeof(COSMERON_MACRO_INTERNAL_NETWORK_POLL_ENTRY), &capacity, outError);

  if (status != STATUS_CONST(SUCCESS) || capacity == 0U) {
    return status;
  }

  descriptors =
      (COSMERON_MACRO_INTERNAL_NETWORK_POLL_ENTRY *)poller->scratchEntries;
  registrationIndices = poller->scratchRegIndices;
  detectClose = poller->scratchDetectClose;
  flags = poller->scratchFlags;
  memset(flags, 0, poller->registrations.size * sizeof(uint32_t));

  for (size_t i = 0U; i < poller->registrations.size; ++i) {
    const MODULE_TYPE(Network, PollRegistration) *r =
        &poller->registrations.data[i];
    MODULE_ITYPE(Network, SocketHandle) primary;
    MODULE_ITYPE(Network, SocketHandle) secondary;
    bool detect =
        r->sourceType == MODULE_CONST(Network, PollSourceType, CONNECTION);

    MODULE_IFUNC(Network, Poller, CurrentHandles)(r, &primary, &secondary);
    count = MODULE_IFUNC(Network, Poller, AppendPollEntry)(
        descriptors, registrationIndices, detectClose, count, primary, i,
        r->interests, detect);
    count = MODULE_IFUNC(Network, Poller, AppendPollEntry)(
        descriptors, registrationIndices, detectClose, count, secondary, i,
        r->interests, false);
  }

  if (count == 0U) {
    return MODULE_IFUNC(Network, PublishSuccess)(outError);
  }

  status = MODULE_IFUNC(Network, Poller, InvokePollArray)(
      descriptors, count, timeout, hasTimeout, &readyCount, outError);
  if (status != STATUS_CONST(SUCCESS)) {
    return status;
  }
  if (readyCount == 0) {
    return MODULE_IFUNC(Network, PublishSuccess)(outError);
  }

  for (size_t i = 0U; i < count; ++i) {
    size_t index = registrationIndices[i];
    short ready = descriptors[i].revents;
    flags[index] |= MODULE_IFUNC(Network, Poller, ResolveReadyFlags)(
        poller->registrations.data[index].interests, detectClose[i],
        descriptors[i].fd, (ready & (POLLERR | POLLNVAL)) != 0,
        (ready & COSMERON_MACRO_INTERNAL_NETWORK_POLL_WRITE_MASK) != 0,
        (ready & COSMERON_MACRO_INTERNAL_NETWORK_POLL_READ_MASK) != 0,
        (ready & POLLHUP) != 0);
  }

  return MODULE_IFUNC(Network, Poller, FlushAllFlags)(poller, events, outError);
}
