# Network

O módulo **Network** fornece uma pilha de rede em C11 sem dependências externas construída sobre a DSL declarativa da Cosmeron, cobrindo endereçamento e parsing IPv4/IPv6, resolução DNS, sockets de baixo nível, conexões TCP com timeout, listeners TCP dual-stack, datagramas UDP e polling escalável de eventos (`epoll` no Linux, `kqueue` no macOS/BSD, `poll` em POSIX genérico, `WSAPoll` no Windows e stubs `NOT_SUPPORTED` em WASI/WASM).

## Cabeçalhos

~~~c
#include "Cosmeron/Modules/Network/Network.h"
~~~

O cabeçalho guarda-chuva inclui todos os 8 subcomponentes:

- `Modules/Network/Error/Error.h`
- `Modules/Network/Address/Address.h`
- `Modules/Network/Resolve/Resolve.h`
- `Modules/Network/Socket/Socket.h`
- `Modules/Network/Connection/Connection.h`
- `Modules/Network/Listener/Listener.h`
- `Modules/Network/Datagram/Datagram.h`
- `Modules/Network/Poll/Poll.h`

---

# Visão Geral

| Subcomponente | Entidades DSL | Responsabilidade |
| --- | --- | --- |
| `Error` | `ENUM_EX(Error)` | 21 códigos de erro de domínio (`NONE` até `UNKNOWN`). |
| `Address` | `ENUM_EX(AddressType)`, `STRUCT(Address)`, `STRUCT(Endpoint)`, `PACKAGE(Address)` | Construtores IPv4/IPv6, `Endpoint`, `Equal`, `Parse` em C11 puro e `Format` conforme RFC 5952. |
| `Resolve` | `PACKAGE(Resolve)` | Resolução de hostnames (`Network_Resolve_Address`) retornando vetores `NetworkAddress` deduplicados. |
| `Socket` | `OBJECT(Socket)` | Ciclo de vida de sockets TCP/UDP, bind/listen/accept/connect, E/S, shutdown e opções (`SetBlocking`, `SetReuseAddress`, `SetKeepAlive`, `SetNoDelay`). |
| `Connection` | `ENUM_EX(ConnectionState)`, `OBJECT(Connection)` | Conexão TCP gerenciada com `Connect`, `ConnectFor`, `Reconnect`, `Read`, `ReadFor`, `ReadExact`, `Write`, `WriteFor`, `WriteAll`, `SetNoDelay`, `SetKeepAlive`, `SetBlocking`, `Shutdown`, `Close`, `Destroy`. |
| `Listener` | `OBJECT(Listener)` | Listener TCP com dual-stack IPv6/IPv4 (`Listen`), bind explícito (`ListenAt`), `SetBlocking`, `Accept` e `LocalEndpoint`. |
| `Datagram` | `OBJECT(Datagram)` | Datagramas UDP sem conexão e com peer vinculado (`Open`, `Bind`, `SetPeer`, `ClearPeer`, `SendTo`, `ReceiveFrom`, `Send`, `Receive`, `SetBlocking`). |
| `Poll` | `STRUCT(PollRegistration)`, `STRUCT(PollEvent)`, `PACKAGE(PollEvent)`, `OBJECT(Poller)` | Polling multi-fonte (`epoll`, `kqueue`, `poll`, `WSAPoll`) com buffers reutilizáveis e busca por handle em $O(\log N)$. |

A emissão de `FunctionTable` pode ser desativada globalmente via `NETWORK_DISABLE_FUNCTION_TABLE` ou por alvo via `NETWORK_<TARGET>_DISABLE_FUNCTION_TABLE`.

---

# Referência Rápida

## `Address` e `Endpoint`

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

## `Listener` e `Connection`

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
