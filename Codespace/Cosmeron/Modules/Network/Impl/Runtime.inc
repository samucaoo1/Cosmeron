#pragma once

#include "Common.inc"

#if OS_WINDOWS

#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>

typedef int (WSAAPI *MODULE_ITYPE(Network, WinSockStartup))(WORD, LPWSADATA);
typedef int (WSAAPI *MODULE_ITYPE(Network, WinSockGetLastError))(void);
typedef SOCKET (WSAAPI *MODULE_ITYPE(Network, WinSockSocket))(int, int, int);
typedef int (WSAAPI *MODULE_ITYPE(Network, WinSockCloseSocket))(SOCKET);
typedef int (WSAAPI *MODULE_ITYPE(Network, WinSockIoctlSocket))(
    SOCKET, long, u_long *);
typedef int (WSAAPI *MODULE_ITYPE(Network, WinSockBind))(
    SOCKET, const struct sockaddr *, int);
typedef int (WSAAPI *MODULE_ITYPE(Network, WinSockListen))(SOCKET, int);
typedef SOCKET (WSAAPI *MODULE_ITYPE(Network, WinSockAccept))(
    SOCKET, struct sockaddr *, int *);
typedef int (WSAAPI *MODULE_ITYPE(Network, WinSockConnect))(
    SOCKET, const struct sockaddr *, int);
typedef int (WSAAPI *MODULE_ITYPE(Network, WinSockSend))(
    SOCKET, const char *, int, int);
typedef int (WSAAPI *MODULE_ITYPE(Network, WinSockReceive))(
    SOCKET, char *, int, int);
typedef int (WSAAPI *MODULE_ITYPE(Network, WinSockSendTo))(
    SOCKET, const char *, int, int, const struct sockaddr *, int);
typedef int (WSAAPI *MODULE_ITYPE(Network, WinSockReceiveFrom))(
    SOCKET, char *, int, int, struct sockaddr *, int *);
typedef int (WSAAPI *MODULE_ITYPE(Network, WinSockShutdown))(SOCKET, int);
typedef int (WSAAPI *MODULE_ITYPE(Network, WinSockSetSockOpt))(
    SOCKET, int, int, const char *, int);
typedef int (WSAAPI *MODULE_ITYPE(Network, WinSockGetSockOpt))(
    SOCKET, int, int, char *, int *);
typedef int (WSAAPI *MODULE_ITYPE(Network, WinSockGetSockName))(
    SOCKET, struct sockaddr *, int *);
typedef int (WSAAPI *MODULE_ITYPE(Network, WinSockGetPeerName))(
    SOCKET, struct sockaddr *, int *);
typedef int (WSAAPI *MODULE_ITYPE(Network, WinSockSelect))(
    int, fd_set *, fd_set *, fd_set *, const struct timeval *);
typedef int (WSAAPI *MODULE_ITYPE(Network, WinSockGetAddrInfo))(
    PCSTR, PCSTR, const ADDRINFOA *, PADDRINFOA *);
typedef void (WSAAPI *MODULE_ITYPE(Network, WinSockFreeAddrInfo))(PADDRINFOA);
typedef int (WSAAPI *MODULE_ITYPE(Network, WinSockPoll))(
    LPWSAPOLLFD, ULONG, INT);
typedef u_short (WSAAPI *MODULE_ITYPE(Network, WinSockHostToNetworkShort))(
    u_short);
typedef u_short (WSAAPI *MODULE_ITYPE(Network, WinSockNetworkToHostShort))(
    u_short);

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Network,
    ISTRUCT(WinSockAPI,
        FIELDS(
            HMODULE module;
            MODULE_ITYPE(Network, WinSockStartup) startup;
            MODULE_ITYPE(Network, WinSockGetLastError) getLastError;
            MODULE_ITYPE(Network, WinSockSocket) socket;
            MODULE_ITYPE(Network, WinSockCloseSocket) closeSocket;
            MODULE_ITYPE(Network, WinSockIoctlSocket) ioctlSocket;
            MODULE_ITYPE(Network, WinSockBind) bind;
            MODULE_ITYPE(Network, WinSockListen) listen;
            MODULE_ITYPE(Network, WinSockAccept) accept;
            MODULE_ITYPE(Network, WinSockConnect) connect;
            MODULE_ITYPE(Network, WinSockSend) send;
            MODULE_ITYPE(Network, WinSockReceive) receive;
            MODULE_ITYPE(Network, WinSockSendTo) sendTo;
            MODULE_ITYPE(Network, WinSockReceiveFrom) receiveFrom;
            MODULE_ITYPE(Network, WinSockShutdown) shutdown;
            MODULE_ITYPE(Network, WinSockSetSockOpt) setSockOpt;
            MODULE_ITYPE(Network, WinSockGetSockOpt) getSockOpt;
            MODULE_ITYPE(Network, WinSockGetSockName) getSockName;
            MODULE_ITYPE(Network, WinSockGetPeerName) getPeerName;
            MODULE_ITYPE(Network, WinSockSelect) select;
            MODULE_ITYPE(Network, WinSockGetAddrInfo) getAddrInfo;
            MODULE_ITYPE(Network, WinSockFreeAddrInfo) freeAddrInfo;
            MODULE_ITYPE(Network, WinSockPoll) poll;
            MODULE_ITYPE(Network, WinSockHostToNetworkShort) hostToNetworkShort;
            MODULE_ITYPE(Network, WinSockNetworkToHostShort) networkToHostShort;
        )
    )
));

static inline MODULE_ITYPE(Network, WinSockAPI) *
MODULE_IFUNC(Network, WinSockAPIGet)(void) {
  static MODULE_ITYPE(Network, WinSockAPI) api = {0};
  return &api;
}

static inline bool MODULE_IFUNC(Network, WinSockAPILoad)(
    MODULE_ITYPE(Network, WinSockAPI) *api) {
  if (api == NULL) {
    return false;
  }

  api->module = LoadLibraryA("ws2_32.dll");
  if (api->module == NULL) {
    return false;
  }

#define COSMERON_MACRO_INTERNAL_NETWORK_LOAD_WINSOCK_SYMBOL(MEMBER, SYMBOL)    \
  do {                                                                         \
    FARPROC symbolAddress = GetProcAddress(api->module, (SYMBOL));             \
    if (symbolAddress == NULL ||                                               \
        sizeof(api->MEMBER) != sizeof(symbolAddress)) {                        \
      goto load_failed;                                                        \
    }                                                                          \
    memcpy(&api->MEMBER, &symbolAddress, sizeof(api->MEMBER));                 \
  } while (0)

  COSMERON_MACRO_INTERNAL_NETWORK_LOAD_WINSOCK_SYMBOL(startup, "WSAStartup");
  COSMERON_MACRO_INTERNAL_NETWORK_LOAD_WINSOCK_SYMBOL(getLastError,
                                                      "WSAGetLastError");
  COSMERON_MACRO_INTERNAL_NETWORK_LOAD_WINSOCK_SYMBOL(socket, "socket");
  COSMERON_MACRO_INTERNAL_NETWORK_LOAD_WINSOCK_SYMBOL(closeSocket,
                                                      "closesocket");
  COSMERON_MACRO_INTERNAL_NETWORK_LOAD_WINSOCK_SYMBOL(ioctlSocket,
                                                      "ioctlsocket");
  COSMERON_MACRO_INTERNAL_NETWORK_LOAD_WINSOCK_SYMBOL(bind, "bind");
  COSMERON_MACRO_INTERNAL_NETWORK_LOAD_WINSOCK_SYMBOL(listen, "listen");
  COSMERON_MACRO_INTERNAL_NETWORK_LOAD_WINSOCK_SYMBOL(accept, "accept");
  COSMERON_MACRO_INTERNAL_NETWORK_LOAD_WINSOCK_SYMBOL(connect, "connect");
  COSMERON_MACRO_INTERNAL_NETWORK_LOAD_WINSOCK_SYMBOL(send, "send");
  COSMERON_MACRO_INTERNAL_NETWORK_LOAD_WINSOCK_SYMBOL(receive, "recv");
  COSMERON_MACRO_INTERNAL_NETWORK_LOAD_WINSOCK_SYMBOL(sendTo, "sendto");
  COSMERON_MACRO_INTERNAL_NETWORK_LOAD_WINSOCK_SYMBOL(receiveFrom, "recvfrom");
  COSMERON_MACRO_INTERNAL_NETWORK_LOAD_WINSOCK_SYMBOL(shutdown, "shutdown");
  COSMERON_MACRO_INTERNAL_NETWORK_LOAD_WINSOCK_SYMBOL(setSockOpt,
                                                      "setsockopt");
  COSMERON_MACRO_INTERNAL_NETWORK_LOAD_WINSOCK_SYMBOL(getSockOpt,
                                                      "getsockopt");
  COSMERON_MACRO_INTERNAL_NETWORK_LOAD_WINSOCK_SYMBOL(getSockName,
                                                      "getsockname");
  COSMERON_MACRO_INTERNAL_NETWORK_LOAD_WINSOCK_SYMBOL(getPeerName,
                                                      "getpeername");
  COSMERON_MACRO_INTERNAL_NETWORK_LOAD_WINSOCK_SYMBOL(select, "select");
  COSMERON_MACRO_INTERNAL_NETWORK_LOAD_WINSOCK_SYMBOL(getAddrInfo,
                                                      "getaddrinfo");
  COSMERON_MACRO_INTERNAL_NETWORK_LOAD_WINSOCK_SYMBOL(freeAddrInfo,
                                                      "freeaddrinfo");
  COSMERON_MACRO_INTERNAL_NETWORK_LOAD_WINSOCK_SYMBOL(poll, "WSAPoll");
  COSMERON_MACRO_INTERNAL_NETWORK_LOAD_WINSOCK_SYMBOL(hostToNetworkShort,
                                                      "htons");
  COSMERON_MACRO_INTERNAL_NETWORK_LOAD_WINSOCK_SYMBOL(networkToHostShort,
                                                      "ntohs");
  return true;

load_failed:
#undef COSMERON_MACRO_INTERNAL_NETWORK_LOAD_WINSOCK_SYMBOL
  FreeLibrary(api->module);
  memset(api, 0, sizeof(*api));
  return false;
}

static inline BOOL CALLBACK MODULE_IFUNC(Network, WinSockInitialize)(
    PINIT_ONCE initOnce, PVOID parameter, PVOID *context) {
  bool *initialized = (bool *)parameter;
  MODULE_ITYPE(Network, WinSockAPI) *api =
      MODULE_IFUNC(Network, WinSockAPIGet)();
  WSADATA data;
  (void)initOnce;
  (void)context;

  *initialized = MODULE_IFUNC(Network, WinSockAPILoad)(api) &&
                 api->startup(MAKEWORD(2, 2), &data) == 0;
  if (!*initialized && api->module != NULL) {
    FreeLibrary(api->module);
    memset(api, 0, sizeof(*api));
  }
  return TRUE;
}

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Network,
    INTERNAL(
        FUNCTION_INLINE(bool, EnsureRuntime, (void), {
          static INIT_ONCE once = INIT_ONCE_STATIC_INIT;
          static bool initialized = false;
          if (!InitOnceExecuteOnce(&once,
                                   MODULE_IFUNC(Network, WinSockInitialize),
                                   &initialized, NULL)) {
            return false;
          }
          return initialized;
        }),

        FUNCTION_INLINE(SOCKET, WinSocket,
                        (int family, int kind, int protocol), {
          return MODULE_IFUNC(Network, WinSockAPIGet)()->socket(
              family, kind, protocol);
        }),

        FUNCTION_INLINE(int, WinCloseSocket, (SOCKET socket), {
          return MODULE_IFUNC(Network, WinSockAPIGet)()->closeSocket(socket);
        }),

        FUNCTION_INLINE(int, WinIoctlSocket,
                        (SOCKET socket, long command, u_long *argument), {
          return MODULE_IFUNC(Network, WinSockAPIGet)()->ioctlSocket(
              socket, command, argument);
        }),

        FUNCTION_INLINE(int, WinGetLastError, (void), {
          return MODULE_IFUNC(Network, WinSockAPIGet)()->getLastError();
        }),

        FUNCTION_INLINE(int, WinBind,
                        (SOCKET socket, const struct sockaddr *address,
                         int length), {
          return MODULE_IFUNC(Network, WinSockAPIGet)()->bind(
              socket, address, length);
        }),

        FUNCTION_INLINE(int, WinListen, (SOCKET socket, int backlog), {
          return MODULE_IFUNC(Network, WinSockAPIGet)()->listen(socket,
                                                                backlog);
        }),

        FUNCTION_INLINE(SOCKET, WinAccept,
                        (SOCKET socket, struct sockaddr *address, int *length), {
          return MODULE_IFUNC(Network, WinSockAPIGet)()->accept(
              socket, address, length);
        }),

        FUNCTION_INLINE(int, WinConnect,
                        (SOCKET socket, const struct sockaddr *address,
                         int length), {
          return MODULE_IFUNC(Network, WinSockAPIGet)()->connect(
              socket, address, length);
        }),

        FUNCTION_INLINE(int, WinSend,
                        (SOCKET socket, const char *buffer, int length,
                         int flags), {
          return MODULE_IFUNC(Network, WinSockAPIGet)()->send(
              socket, buffer, length, flags);
        }),

        FUNCTION_INLINE(int, WinReceive,
                        (SOCKET socket, char *buffer, int length, int flags), {
          return MODULE_IFUNC(Network, WinSockAPIGet)()->receive(
              socket, buffer, length, flags);
        }),

        FUNCTION_INLINE(int, WinSendTo,
                        (SOCKET socket, const char *buffer, int length,
                         int flags, const struct sockaddr *address,
                         int addressLength), {
          return MODULE_IFUNC(Network, WinSockAPIGet)()->sendTo(
              socket, buffer, length, flags, address, addressLength);
        }),

        FUNCTION_INLINE(int, WinReceiveFrom,
                        (SOCKET socket, char *buffer, int length, int flags,
                         struct sockaddr *address, int *addressLength), {
          return MODULE_IFUNC(Network, WinSockAPIGet)()->receiveFrom(
              socket, buffer, length, flags, address, addressLength);
        }),

        FUNCTION_INLINE(int, WinShutdown, (SOCKET socket, int direction), {
          return MODULE_IFUNC(Network, WinSockAPIGet)()->shutdown(
              socket, direction);
        }),

        FUNCTION_INLINE(int, WinSetSockOpt,
                        (SOCKET socket, int level, int option,
                         const char *value, int length), {
          return MODULE_IFUNC(Network, WinSockAPIGet)()->setSockOpt(
              socket, level, option, value, length);
        }),

        FUNCTION_INLINE(int, WinGetSockOpt,
                        (SOCKET socket, int level, int option, char *value,
                         int *length), {
          return MODULE_IFUNC(Network, WinSockAPIGet)()->getSockOpt(
              socket, level, option, value, length);
        }),

        FUNCTION_INLINE(int, WinGetSockName,
                        (SOCKET socket, struct sockaddr *address,
                         int *length), {
          return MODULE_IFUNC(Network, WinSockAPIGet)()->getSockName(
              socket, address, length);
        }),

        FUNCTION_INLINE(int, WinGetPeerName,
                        (SOCKET socket, struct sockaddr *address,
                         int *length), {
          return MODULE_IFUNC(Network, WinSockAPIGet)()->getPeerName(
              socket, address, length);
        }),

        FUNCTION_INLINE(int, WinSelect,
                        (int count, fd_set *readSet, fd_set *writeSet,
                         fd_set *errorSet, const struct timeval *timeout), {
          return MODULE_IFUNC(Network, WinSockAPIGet)()->select(
              count, readSet, writeSet, errorSet, timeout);
        }),

        FUNCTION_INLINE(int, WinGetAddrInfo,
                        (PCSTR host, PCSTR service, const ADDRINFOA *hints,
                         PADDRINFOA *result), {
          return MODULE_IFUNC(Network, WinSockAPIGet)()->getAddrInfo(
              host, service, hints, result);
        }),

        FUNCTION_INLINE(void, WinFreeAddrInfo, (PADDRINFOA result), {
          MODULE_IFUNC(Network, WinSockAPIGet)()->freeAddrInfo(result);
        }),

        FUNCTION_INLINE(int, WinPoll,
                        (LPWSAPOLLFD descriptors, ULONG count, INT timeout), {
          return MODULE_IFUNC(Network, WinSockAPIGet)()->poll(
              descriptors, count, timeout);
        }),

        FUNCTION_INLINE(u_short, WinHostToNetworkShort, (u_short value), {
          return MODULE_IFUNC(Network, WinSockAPIGet)()->hostToNetworkShort(
              value);
        }),

        FUNCTION_INLINE(u_short, WinNetworkToHostShort, (u_short value), {
          return MODULE_IFUNC(Network, WinSockAPIGet)()->networkToHostShort(
              value);
        })
    )
));

#else

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Network,
    INTERNAL(
        FUNCTION_INLINE(bool, EnsureRuntime, (), {
          return (bool)COSMERON_NETWORK_HAS_NATIVE_SOCKETS;
        })
    )
));

#endif

/* EOF */
