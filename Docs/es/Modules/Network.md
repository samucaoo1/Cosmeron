# Network

El módulo **Network** ofrece una pila de red en C11 sin dependencias externas construida sobre la DSL declarativa de Cosmeron, cubriendo direccionamiento y parsing IPv4/IPv6, resolución DNS, sockets de bajo nivel, conexiones TCP con timeout, listeners TCP dual-stack, datagramas UDP y polling escalable de eventos (`epoll` en Linux, `kqueue` en macOS/BSD, `poll` en POSIX genérico, `WSAPoll` en Windows y stubs `NOT_SUPPORTED` en WASI/WASM).

## Encabezados

~~~c
#include "Cosmeron/Modules/Network/Network.h"
~~~

El encabezado paraguas incluye los 8 subcomponentes:

- `Modules/Network/Error/Error.h`
- `Modules/Network/Address/Address.h`
- `Modules/Network/Resolve/Resolve.h`
- `Modules/Network/Socket/Socket.h`
- `Modules/Network/Connection/Connection.h`
- `Modules/Network/Listener/Listener.h`
- `Modules/Network/Datagram/Datagram.h`
- `Modules/Network/Poll/Poll.h`

---

# Resumen

| Subcomponente | Entidades DSL | Responsabilidad |
| --- | --- | --- |
| `Error` | `ENUM_EX(Error)` | 21 códigos de error de dominio (`NONE` hasta `UNKNOWN`). |
| `Address` | `ENUM_EX(AddressType)`, `STRUCT(Address)`, `STRUCT(Endpoint)`, `PACKAGE(Address)` | Constructores IPv4/IPv6, `Endpoint`, `Equal`, `Parse` en C11 puro y `Format` según RFC 5952. |
| `Resolve` | `PACKAGE(Resolve)` | Resolución de nombres (`Network_Resolve_Address`) devolviendo vectores `NetworkAddress` deduplicados. |
| `Socket` | `OBJECT(Socket)` | Ciclo de vida de sockets TCP/UDP, bind/listen/accept/connect, E/S, shutdown y opciones (`SetBlocking`, `SetReuseAddress`, `SetKeepAlive`, `SetNoDelay`). |
| `Connection` | `ENUM_EX(ConnectionState)`, `OBJECT(Connection)` | Conexión TCP administrada con `Connect`, `ConnectFor`, `Reconnect`, `Read`, `ReadFor`, `ReadExact`, `Write`, `WriteFor`, `WriteAll`, `SetNoDelay`, `SetKeepAlive`, `SetBlocking`, `Shutdown`, `Close`, `Destroy`. |
| `Listener` | `OBJECT(Listener)` | Listener TCP dual-stack IPv6/IPv4 (`Listen`), enlace explícito (`ListenAt`), `SetBlocking`, `Accept` y `LocalEndpoint`. |
| `Datagram` | `OBJECT(Datagram)` | Datagramas UDP sin conexión y con peer asociado (`Open`, `Bind`, `SetPeer`, `ClearPeer`, `SendTo`, `ReceiveFrom`, `Send`, `Receive`, `SetBlocking`). |
| `Poll` | `STRUCT(PollRegistration)`, `STRUCT(PollEvent)`, `PACKAGE(PollEvent)`, `OBJECT(Poller)` | Polling multifuente (`epoll`, `kqueue`, `poll`, `WSAPoll`) con búferes reutilizables y búsqueda por handle en $O(\log N)$. |

La emisión de `FunctionTable` puede desactivarse globalmente mediante `NETWORK_DISABLE_FUNCTION_TABLE` o por objetivo mediante `NETWORK_<TARGET>_DISABLE_FUNCTION_TABLE`.

---

# Referencia Rápida

## `Address` y `Endpoint`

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

## `Listener` y `Connection`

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
