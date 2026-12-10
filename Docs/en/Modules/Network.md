# Network

The **Network** module provides a zero-dependency C11 networking stack built around Cosmeron's declarative DSL, covering IPv4/IPv6 addressing and parsing, DNS resolution, low-level sockets, TCP connections with timeouts, dual-stack TCP listeners, UDP datagrams, and scalable event polling (`epoll` on Linux, `kqueue` on macOS/BSD, `poll` on generic POSIX, `WSAPoll` on Windows, and `NOT_SUPPORTED` stubs on WASI/WASM).

## Headers

~~~c
#include "Cosmeron/Modules/Network/Network.h"
~~~

The umbrella header includes all 8 subcomponents:

- `Modules/Network/Error/Error.h`
- `Modules/Network/Address/Address.h`
- `Modules/Network/Resolve/Resolve.h`
- `Modules/Network/Socket/Socket.h`
- `Modules/Network/Connection/Connection.h`
- `Modules/Network/Listener/Listener.h`
- `Modules/Network/Datagram/Datagram.h`
- `Modules/Network/Poll/Poll.h`

---

# Overview

| Subcomponent | DSL Entities | Responsibility |
| --- | --- | --- |
| `Error` | `ENUM_EX(Error)` | 21 domain error codes (`NONE` through `UNKNOWN`). |
| `Address` | `ENUM_EX(AddressType)`, `STRUCT(Address)`, `STRUCT(Endpoint)`, `PACKAGE(Address)` | IPv4/IPv6 constructors (`IPv4`, `IPv6`), `Endpoint`, `Equal`, pure C11 `Parse` and RFC 5952 `Format`. |
| `Resolve` | `PACKAGE(Resolve)` | Hostname resolution (`Network_Resolve_Address`) returning deduplicated `NetworkAddress` vectors. |
| `Socket` | `OBJECT(Socket)` | Low-level TCP/UDP socket lifecycle, bind/listen/accept/connect, I/O, shutdown, and socket options (`SetBlocking`, `SetReuseAddress`, `SetKeepAlive`, `SetNoDelay`). |
| `Connection` | `ENUM_EX(ConnectionState)`, `OBJECT(Connection)` | Managed TCP client/accepted connection with `Connect`, `ConnectFor`, `Reconnect`, `Read`, `ReadFor`, `ReadExact`, `Write`, `WriteFor`, `WriteAll`, `SetNoDelay`, `SetKeepAlive`, `SetBlocking`, `Shutdown`, `Close`, `Destroy`. |
| `Listener` | `OBJECT(Listener)` | TCP server listener with dual-stack IPv6/IPv4 (`Listen`), explicit binding (`ListenAt`), `SetBlocking`, `Accept`, and `LocalEndpoint`. |
| `Datagram` | `OBJECT(Datagram)` | Connectionless and peer-bound UDP datagrams (`Open`, `Bind`, `SetPeer`, `ClearPeer`, `SendTo`, `ReceiveFrom`, `Send`, `Receive`, `SetBlocking`). |
| `Poll` | `STRUCT(PollRegistration)`, `STRUCT(PollEvent)`, `PACKAGE(PollEvent)`, `OBJECT(Poller)` | Multi-source readiness polling (`epoll`, `kqueue`, `poll`, `WSAPoll`) with reusable scratch buffers and $O(\log N)$ handle lookup. |

`FunctionTable` emission can be disabled globally via `NETWORK_DISABLE_FUNCTION_TABLE` or per target via `NETWORK_<TARGET>_DISABLE_FUNCTION_TABLE`.

---

# Quick Reference

## `Address` & `Endpoint`

~~~c
MODULE_TYPE(Network, Endpoint) ep;
char text[64];
size_t len = 0U;

if (MODULE_CALL(Network, Address, Endpoint, Parse, ("127.0.0.1:8080", &ep)) ==
    STATUS_CONST(SUCCESS)) {
  (void)MODULE_CALL(Network, Address, Endpoint, Format,
                    (&ep, text, sizeof(text), &len));
}
~~~

## `Listener` & `Connection`

~~~c
MODULE_TYPE(Network, Listener) listener;
MODULE_TYPE(Network, Connection) client;
MODULE_TYPE(Network, Connection) accepted;
MODULE_ENUM(Network, Error) err = MODULE_CONST(Network, Error, NONE);

MODULE_CALL(Network, Listener, Create, (&listener));
MODULE_CALL(Network, Connection, Create, (&client));
MODULE_CALL(Network, Connection, Create, (&accepted));

if (MODULE_CALL(Network, Listener, Listen, (&listener, 8080U, &err)) ==
    STATUS_CONST(SUCCESS)) {
  /* Connect, Accept, ReadFor/WriteFor/ReadExact/WriteAll... */
}

MODULE_CALL(Network, Connection, Destroy, (&accepted));
MODULE_CALL(Network, Connection, Destroy, (&client));
MODULE_CALL(Network, Listener, Close, (&listener));
~~~

## `Poller`

~~~c
MODULE_TYPE(Network, Poller) poller;
MODULE_TYPED(Array, Vector, NetworkPollEvent) events;
uint64_t handle = 0U;
MODULE_ENUM(Network, Error) err = MODULE_CONST(Network, Error, NONE);

MODULE_CALL(Network, Poller, Create, (&poller));
MODULE_FUNC(Array, Vector, NetworkPollEvent, Create)(&events, 0U);
MODULE_CALL(Network, Poller, AddListener,
            (&poller, &listener,
             MODULE_CONST(Network, PollEventFlag, ACCEPT), NULL, &handle,
             &err));
MODULE_CALL(Network, Poller, Wait, (&poller, &events, &err));
MODULE_FUNC(Array, Vector, NetworkPollEvent, Destroy)(&events);
MODULE_CALL(Network, Poller, Destroy, (&poller));
~~~
