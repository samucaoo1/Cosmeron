#pragma once

#include "../../../Chrono/Math/Math.h"
#include "../../../Chrono/Clock/Clock.h"

#if OS_WINDOWS
#include <winsock2.h>
#include <ws2tcpip.h>

typedef SOCKET MODULE_ITYPE(Network, SocketHandle);
typedef int MODULE_ITYPE(Network, SocketLength);

#define COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_INVALID INVALID_SOCKET
#define COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_ERROR SOCKET_ERROR
#define COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_CLOSE(h)                        \
  MODULE_IFUNC(Network, WinCloseSocket)(h)
#define COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_ERROR_CODE()                    \
  MODULE_IFUNC(Network, WinGetLastError)()
#define COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_HTONS(value)                    \
  MODULE_IFUNC(Network, WinHostToNetworkShort)(value)
#define COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_NTOHS(value)                    \
  MODULE_IFUNC(Network, WinNetworkToHostShort)(value)
#define COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_CREATE                          \
  MODULE_IFUNC(Network, WinSocket)
#define COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_BIND                            \
  MODULE_IFUNC(Network, WinBind)
#define COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_LISTEN                          \
  MODULE_IFUNC(Network, WinListen)
#define COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_ACCEPT                          \
  MODULE_IFUNC(Network, WinAccept)
#define COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_CONNECT                         \
  MODULE_IFUNC(Network, WinConnect)
#define COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_SEND                            \
  MODULE_IFUNC(Network, WinSend)
#define COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_RECV                            \
  MODULE_IFUNC(Network, WinReceive)
#define COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_SENDTO                          \
  MODULE_IFUNC(Network, WinSendTo)
#define COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_RECVFROM                        \
  MODULE_IFUNC(Network, WinReceiveFrom)
#define COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_SHUTDOWN                        \
  MODULE_IFUNC(Network, WinShutdown)
#define COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_SETSOCKOPT                      \
  MODULE_IFUNC(Network, WinSetSockOpt)
#define COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_GETSOCKOPT                      \
  MODULE_IFUNC(Network, WinGetSockOpt)
#define COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_GETSOCKNAME                     \
  MODULE_IFUNC(Network, WinGetSockName)
#define COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_GETPEERNAME                     \
  MODULE_IFUNC(Network, WinGetPeerName)
#define COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_SELECT                          \
  MODULE_IFUNC(Network, WinSelect)
#define COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_POLL                            \
  MODULE_IFUNC(Network, WinPoll)

#elif OS_POSIX
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/types.h>
#include <unistd.h>

typedef int MODULE_ITYPE(Network, SocketHandle);
typedef socklen_t MODULE_ITYPE(Network, SocketLength);

#define COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_INVALID (-1)
#define COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_ERROR (-1)
#define COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_CLOSE(h) close(h)
#define COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_ERROR_CODE() errno
#define COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_HTONS(value) htons(value)
#define COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_NTOHS(value) ntohs(value)
#define COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_CREATE socket
#define COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_BIND bind
#define COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_LISTEN listen
#define COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_ACCEPT accept
#define COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_CONNECT connect
#define COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_SEND send
#define COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_RECV recv
#define COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_SENDTO sendto
#define COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_RECVFROM recvfrom
#define COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_SHUTDOWN shutdown
#define COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_SETSOCKOPT setsockopt
#define COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_GETSOCKOPT getsockopt
#define COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_GETSOCKNAME getsockname
#define COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_GETPEERNAME getpeername
#define COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_SELECT select

#else

typedef int MODULE_ITYPE(Network, SocketHandle);
typedef size_t MODULE_ITYPE(Network, SocketLength);

#define COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_INVALID (-1)
#define COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_ERROR (-1)

#endif

/* ========================================================================== */
/* Internal OS Socket Helpers (platform-branched outside macro args)          */
/* ========================================================================== */

static inline bool MODULE_IFUNC(Network, Socket, ComputeRemainingSpan)(
    bool trackDeadline, MODULE_TYPE(Chrono, ClockPoint) start,
    MODULE_TYPE(Chrono, Span) timeout, MODULE_TYPE(Chrono, Span) *outRemaining) {
  *outRemaining = timeout;
  if (trackDeadline) {
    MODULE_TYPE(Chrono, ClockPoint) now;
    MODULE_TYPE(Chrono, Span) elapsed;
    if (MODULE_FUNC(Chrono, Clock, Now)(&now) == STATUS_CONST(SUCCESS) &&
        MODULE_FUNC(Chrono, Clock, SpanBetween)(start, now, &elapsed) ==
            STATUS_CONST(SUCCESS)) {
      if (elapsed.nanoseconds >= timeout.nanoseconds) {
        return false;
      }
      outRemaining->nanoseconds = timeout.nanoseconds - elapsed.nanoseconds;
    }
  }
  return true;
}

#if COSMERON_NETWORK_HAS_NATIVE_SOCKETS

static inline bool MODULE_IFUNC(Network, Socket, DescriptorSetContains)(
    MODULE_ITYPE(Network, SocketHandle) handle, const fd_set *set) {
#if OS_WINDOWS
  if (set == NULL) {
    return false;
  }
  for (u_int index = 0U; index < set->fd_count; ++index) {
    if (set->fd_array[index] == handle) {
      return true;
    }
  }
  return false;
#else
  return set != NULL && FD_ISSET(handle, set) != 0;
#endif
}

static inline MODULE_ENUM(Network, Error)
MODULE_IFUNC(Network, Socket, MapNativeError)(int error) {
#if OS_WINDOWS
  switch (error) {
  case WSAEWOULDBLOCK:
  case WSAEINPROGRESS:
  case WSAEALREADY:
    return MODULE_CONST(Network, Error, WOULD_BLOCK);
  case WSAETIMEDOUT:
    return MODULE_CONST(Network, Error, TIMEOUT);
  case WSAECONNREFUSED:
    return MODULE_CONST(Network, Error, CONNECTION_REFUSED);
  case WSAECONNRESET:
    return MODULE_CONST(Network, Error, CONNECTION_RESET);
  case WSAECONNABORTED:
    return MODULE_CONST(Network, Error, CONNECTION_ABORTED);
  case WSAENOTCONN:
    return MODULE_CONST(Network, Error, NOT_CONNECTED);
  case WSAEISCONN:
    return MODULE_CONST(Network, Error, ALREADY_CONNECTED);
  case WSAEHOSTUNREACH:
    return MODULE_CONST(Network, Error, HOST_UNREACHABLE);
  case WSAENETUNREACH:
    return MODULE_CONST(Network, Error, NETWORK_UNREACHABLE);
  case WSAEADDRINUSE:
    return MODULE_CONST(Network, Error, ADDRESS_IN_USE);
  case WSAEADDRNOTAVAIL:
    return MODULE_CONST(Network, Error, ADDRESS_UNAVAILABLE);
  case WSAEACCES:
    return MODULE_CONST(Network, Error, PERMISSION_DENIED);
  case WSAEMSGSIZE:
    return MODULE_CONST(Network, Error, MESSAGE_TOO_LARGE);
  case WSAEPROTONOSUPPORT:
    return MODULE_CONST(Network, Error, PROTOCOL_UNSUPPORTED);
  case WSAEAFNOSUPPORT:
    return MODULE_CONST(Network, Error, ADDRESS_FAMILY_UNSUPPORTED);
  case WSAENOBUFS:
    return MODULE_CONST(Network, Error, RESOURCE_EXHAUSTED);
  default:
    return MODULE_CONST(Network, Error, UNKNOWN);
  }
#else
  switch (error) {
  case EAGAIN:
#if EWOULDBLOCK != EAGAIN
  case EWOULDBLOCK:
#endif
  case EINPROGRESS:
  case EALREADY:
    return MODULE_CONST(Network, Error, WOULD_BLOCK);
  case ETIMEDOUT:
    return MODULE_CONST(Network, Error, TIMEOUT);
  case ECONNREFUSED:
    return MODULE_CONST(Network, Error, CONNECTION_REFUSED);
  case ECONNRESET:
    return MODULE_CONST(Network, Error, CONNECTION_RESET);
  case ECONNABORTED:
    return MODULE_CONST(Network, Error, CONNECTION_ABORTED);
  case ENOTCONN:
    return MODULE_CONST(Network, Error, NOT_CONNECTED);
  case EISCONN:
    return MODULE_CONST(Network, Error, ALREADY_CONNECTED);
  case EHOSTUNREACH:
    return MODULE_CONST(Network, Error, HOST_UNREACHABLE);
  case ENETUNREACH:
    return MODULE_CONST(Network, Error, NETWORK_UNREACHABLE);
  case EADDRINUSE:
    return MODULE_CONST(Network, Error, ADDRESS_IN_USE);
  case EADDRNOTAVAIL:
    return MODULE_CONST(Network, Error, ADDRESS_UNAVAILABLE);
  case EACCES:
    return MODULE_CONST(Network, Error, PERMISSION_DENIED);
  case EMSGSIZE:
    return MODULE_CONST(Network, Error, MESSAGE_TOO_LARGE);
  case EPROTONOSUPPORT:
    return MODULE_CONST(Network, Error, PROTOCOL_UNSUPPORTED);
  case EAFNOSUPPORT:
    return MODULE_CONST(Network, Error, ADDRESS_FAMILY_UNSUPPORTED);
  case EMFILE:
  case ENFILE:
  case ENOBUFS:
  case ENOMEM:
    return MODULE_CONST(Network, Error, RESOURCE_EXHAUSTED);
  default:
    return MODULE_CONST(Network, Error, UNKNOWN);
  }
#endif
}

static inline OPSTATUS MODULE_IFUNC(Network, Socket, PublishNativeError)(
    MODULE_ENUM(Network, Error) *outError) {
  MODULE_ENUM(Network, Error) domainError =
      MODULE_IFUNC(Network, Socket, MapNativeError)(
          COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_ERROR_CODE());
  return MODULE_IFUNC(Network, PublishError)(outError, domainError,
                                             STATUS_CONST(GENERIC_ERROR));
}

static inline OPSTATUS MODULE_IFUNC(Network, Socket, PublishNativeStatus)(
    bool ok, MODULE_ENUM(Network, Error) *outError) {
  if (ok) {
    return MODULE_IFUNC(Network, PublishSuccess)(outError);
  }
  return MODULE_IFUNC(Network, Socket, PublishNativeError)(outError);
}

static inline bool MODULE_IFUNC(Network, Socket, SetBlockingNative)(
    MODULE_ITYPE(Network, SocketHandle) handle, bool blocking) {
#if OS_WINDOWS
  u_long mode = blocking ? 0UL : 1UL;
  return MODULE_IFUNC(Network, WinIoctlSocket)(handle, FIONBIO, &mode) == 0;
#else
  int flags = fcntl(handle, F_GETFL, 0);
  if (flags == -1) {
    return false;
  }
  flags = blocking ? (flags & ~O_NONBLOCK) : (flags | O_NONBLOCK);
  return fcntl(handle, F_SETFL, flags) == 0;
#endif
}

static inline int MODULE_IFUNC(Network, Socket, SpanToPollMs)(
    MODULE_TYPE(Chrono, Span) timeout) {
  int64_t ms;
  if (timeout.nanoseconds <= 0) {
    return 0;
  }
  ms = timeout.nanoseconds /
       MODULE_CONST(Chrono, Math, NANOSECONDS_PER_MILLISECOND);
  if (timeout.nanoseconds %
          MODULE_CONST(Chrono, Math, NANOSECONDS_PER_MILLISECOND) !=
      0) {
    ++ms;
  }
  if (ms > INT_MAX) {
    ms = INT_MAX;
  }
  return (int)ms;
}

static inline OPSTATUS MODULE_IFUNC(Network, Socket, WaitReady)(
    MODULE_ITYPE(Network, SocketHandle) handle, bool watchRead, bool watchWrite,
    MODULE_TYPE(Chrono, Span) timeout, MODULE_ENUM(Network, Error) *outError) {
  MODULE_TYPE(Chrono, ClockPoint) deadlineStart = {0};
  bool hasDeadline = timeout.nanoseconds > 0;

  if (handle == COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_INVALID) {
    return MODULE_IFUNC(Network, PublishError)(
        outError, MODULE_CONST(Network, Error, NOT_CONNECTED),
        STATUS_CONST(GENERIC_ERROR));
  }
  if (timeout.nanoseconds < 0) {
    return MODULE_IFUNC(Network, PublishInvalid)(outError);
  }
  if (hasDeadline &&
      MODULE_FUNC(Chrono, Clock, Now)(&deadlineStart) != STATUS_CONST(SUCCESS)) {
    hasDeadline = false;
  }

  for (;;) {
    MODULE_TYPE(Chrono, Span) remaining;
    int timeoutMs;
    int result;

    if (!MODULE_IFUNC(Network, Socket, ComputeRemainingSpan)(
            hasDeadline, deadlineStart, timeout, &remaining)) {
      return MODULE_IFUNC(Network, PublishError)(
          outError, MODULE_CONST(Network, Error, TIMEOUT),
          STATUS_CONST(GENERIC_ERROR));
    }

    timeoutMs = MODULE_IFUNC(Network, Socket, SpanToPollMs)(remaining);

#if OS_WINDOWS
    WSAPOLLFD descriptor;
    descriptor.fd = handle;
    descriptor.events = 0;
    if (watchRead) {
      descriptor.events |= POLLRDNORM;
    }
    if (watchWrite) {
      descriptor.events |= POLLWRNORM;
    }
    descriptor.revents = 0;
    result =
        COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_POLL(&descriptor, 1UL, timeoutMs);
#else
    struct pollfd descriptor;
    descriptor.fd = handle;
    descriptor.events = 0;
    if (watchRead) {
      descriptor.events |= POLLIN;
    }
    if (watchWrite) {
      descriptor.events |= POLLOUT;
    }
    descriptor.revents = 0;
    result = poll(&descriptor, 1U, timeoutMs);
    if (result < 0 && errno == EINTR) {
      continue;
    }
#endif

    if (result == 0) {
      return MODULE_IFUNC(Network, PublishError)(
          outError, MODULE_CONST(Network, Error, TIMEOUT),
          STATUS_CONST(GENERIC_ERROR));
    }
    if (result == COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_ERROR) {
      return MODULE_IFUNC(Network, Socket, PublishNativeError)(outError);
    }
    return MODULE_IFUNC(Network, PublishSuccess)(outError);
  }
}

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Network,
    INTERNAL_EX(Socket,
        FUNCTION_INLINE(int, NativeFamily,
                        (MODULE_ENUM(Network, AddressType) type), {
          return type == MODULE_CONST(Network, AddressType, IPV6) ? AF_INET6
                                                                  : AF_INET;
        }),

        PREDICATE_INLINE(EndpointToNative,
                         (const MODULE_TYPE(Network, Endpoint) *endpoint,
                          struct sockaddr_storage *storage,
                          MODULE_ITYPE(Network, SocketLength) *length), {
          memset(storage, 0, sizeof(*storage));
          if (endpoint->address.type ==
              MODULE_CONST(Network, AddressType, IPV4)) {
            struct sockaddr_in *address = (struct sockaddr_in *)storage;
            address->sin_family = AF_INET;
            address->sin_port =
                COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_HTONS(endpoint->port);
            memcpy(&address->sin_addr, endpoint->address.bytes.ipv4, 4U);
            *length = (MODULE_ITYPE(Network, SocketLength))sizeof(*address);
            return true;
          }
          if (endpoint->address.type ==
              MODULE_CONST(Network, AddressType, IPV6)) {
            struct sockaddr_in6 *address = (struct sockaddr_in6 *)storage;
            address->sin6_family = AF_INET6;
            address->sin6_port =
                COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_HTONS(endpoint->port);
            memcpy(&address->sin6_addr, endpoint->address.bytes.ipv6, 16U);
            *length = (MODULE_ITYPE(Network, SocketLength))sizeof(*address);
            return true;
          }
          return false;
        }),

        PREDICATE_INLINE(EndpointFromNative,
                         (const struct sockaddr *native,
                          MODULE_TYPE(Network, Endpoint) *endpoint), {
          if (native->sa_family == AF_INET) {
            const struct sockaddr_in *address =
                (const struct sockaddr_in *)native;
            endpoint->address.type =
                MODULE_CONST(Network, AddressType, IPV4);
            memcpy(endpoint->address.bytes.ipv4, &address->sin_addr, 4U);
            endpoint->port =
                COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_NTOHS(address->sin_port);
            return true;
          }
          if (native->sa_family == AF_INET6) {
            const struct sockaddr_in6 *address =
                (const struct sockaddr_in6 *)native;
            endpoint->address.type =
                MODULE_CONST(Network, AddressType, IPV6);
            memcpy(endpoint->address.bytes.ipv6, &address->sin6_addr, 16U);
            endpoint->port = COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_NTOHS(
                address->sin6_port);
            return true;
          }
          return false;
        }),

        PROCEDURE_INLINE(QueryLocalEndpoint,
                         (MODULE_ITYPE(Network, SocketHandle) handle,
                          MODULE_TYPE(Network, Endpoint) *outEndpoint), {
          struct sockaddr_storage native;
          MODULE_ITYPE(Network, SocketLength) length =
              (MODULE_ITYPE(Network, SocketLength))sizeof(native);
          if (COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_GETSOCKNAME(
                  handle, (struct sockaddr *)&native, &length) == 0) {
            (void)MODULE_IFUNC(Network, Socket, EndpointFromNative)(
                (struct sockaddr *)&native, outEndpoint);
          }
        }),

        PROCEDURE_INLINE(QueryPeerEndpoint,
                         (MODULE_ITYPE(Network, SocketHandle) handle,
                          MODULE_TYPE(Network, Endpoint) *outEndpoint), {
          struct sockaddr_storage native;
          MODULE_ITYPE(Network, SocketLength) length =
              (MODULE_ITYPE(Network, SocketLength))sizeof(native);
          if (COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_GETPEERNAME(
                  handle, (struct sockaddr *)&native, &length) == 0) {
            (void)MODULE_IFUNC(Network, Socket, EndpointFromNative)(
                (struct sockaddr *)&native, outEndpoint);
          }
        })
    )
));

#else

static inline OPSTATUS MODULE_IFUNC(Network, Socket, WaitReady)(
    MODULE_ITYPE(Network, SocketHandle) handle, bool watchRead, bool watchWrite,
    MODULE_TYPE(Chrono, Span) timeout, MODULE_ENUM(Network, Error) *outError) {
  (void)handle;
  (void)watchRead;
  (void)watchWrite;
  (void)timeout;
  return MODULE_IFUNC(Network, PublishUnsupported)(outError);
}

static inline void MODULE_IFUNC(Network, Socket, QueryLocalEndpoint)(
    MODULE_ITYPE(Network, SocketHandle) handle,
    MODULE_TYPE(Network, Endpoint) *outEndpoint) {
  (void)handle;
  (void)outEndpoint;
}

static inline void MODULE_IFUNC(Network, Socket, QueryPeerEndpoint)(
    MODULE_ITYPE(Network, SocketHandle) handle,
    MODULE_TYPE(Network, Endpoint) *outEndpoint) {
  (void)handle;
  (void)outEndpoint;
}

#endif /* COSMERON_NETWORK_HAS_NATIVE_SOCKETS */

/* EOF */
