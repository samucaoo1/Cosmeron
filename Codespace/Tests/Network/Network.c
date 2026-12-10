#include "../../Cosmeron/Modules/Network/Network.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

/* ========================================================================== */
/* 1. Address & Endpoint                                                      */
/* ========================================================================== */

static void TestAddress(void) {
  MODULE_TYPE(Network, Address) ipv4;
  MODULE_TYPE(Network, Address) ipv4Loopback;
  MODULE_TYPE(Network, Address) ipv4Any;
  MODULE_TYPE(Network, Address) ipv6Any;
  MODULE_TYPE(Network, Address) ipv6Loopback;
  MODULE_TYPE(Network, Address) ipv6Custom;
  MODULE_TYPE(Network, Address) parsed;
  MODULE_TYPE(Network, Endpoint) endpoint;
  MODULE_TYPE(Network, Endpoint) endpoint2;
  char buffer[64];
  size_t length = 0U;

  MODULE_CALL(Network, Address, IPv4, Create, (&ipv4, 127U, 0U, 0U, 1U));
  MODULE_CALL(Network, Address, IPv4, Loopback, (&ipv4Loopback));
  MODULE_CALL(Network, Address, IPv4, Any, (&ipv4Any));

  assert(ipv4.type == MODULE_CONST(Network, AddressType, IPV4));
  assert(MODULE_CALL(Network, Address, Equal, (&ipv4, &ipv4Loopback)));
  assert(!MODULE_CALL(Network, Address, Equal, (&ipv4, &ipv4Any)));
  assert(!MODULE_CALL(Network, Address, Equal, (NULL, &ipv4)));

  MODULE_CALL(Network, Address, IPv6, Any, (&ipv6Any));
  MODULE_CALL(Network, Address, IPv6, Loopback, (&ipv6Loopback));
  assert(ipv6Loopback.type == MODULE_CONST(Network, AddressType, IPV6));
  assert(ipv6Loopback.bytes.ipv6[15] == 1U);
  assert(!MODULE_CALL(Network, Address, Equal, (&ipv6Any, &ipv6Loopback)));
  assert(!MODULE_CALL(Network, Address, Equal, (&ipv4Loopback, &ipv6Loopback)));

  {
    const uint8_t raw[16] = {0x20U, 0x01U, 0x0DU, 0xB8U, 0U, 0U, 0U, 0U,
                             0U,    0U,    0U,    0U,    0U, 0U, 0U, 1U};
    MODULE_CALL(Network, Address, IPv6, Create, (&ipv6Custom, raw));
    assert(MODULE_CALL(Network, Address, Format,
                       (&ipv6Custom, buffer, sizeof(buffer), &length)) ==
           STATUS_CONST(SUCCESS));
    assert(strcmp(buffer, "2001:db8::1") == 0);
  }

  /* Address Parse & Format */
  assert(MODULE_CALL(Network, Address, Parse, ("192.168.1.42", &parsed)) ==
         STATUS_CONST(SUCCESS));
  assert(parsed.type == MODULE_CONST(Network, AddressType, IPV4));
  assert(parsed.bytes.ipv4[0] == 192U && parsed.bytes.ipv4[3] == 42U);
  assert(MODULE_CALL(Network, Address, Format,
                     (&parsed, buffer, sizeof(buffer), &length)) ==
         STATUS_CONST(SUCCESS));
  assert(strcmp(buffer, "192.168.1.42") == 0);

  assert(MODULE_CALL(Network, Address, Parse, ("::1", &parsed)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Network, Address, Equal, (&parsed, &ipv6Loopback)));
  assert(MODULE_CALL(Network, Address, Format,
                     (&parsed, buffer, sizeof(buffer), &length)) ==
         STATUS_CONST(SUCCESS));
  assert(strcmp(buffer, "::1") == 0);

  assert(MODULE_CALL(Network, Address, Parse, ("::ffff:127.0.0.1", &parsed)) ==
         STATUS_CONST(SUCCESS));
  assert(parsed.type == MODULE_CONST(Network, AddressType, IPV6));
  assert(parsed.bytes.ipv6[10] == 0xFFU && parsed.bytes.ipv6[11] == 0xFFU &&
         parsed.bytes.ipv6[12] == 127U && parsed.bytes.ipv6[15] == 1U);

  /* Invalid addresses */
  assert(MODULE_CALL(Network, Address, Parse, ("256.0.0.1", &parsed)) ==
         STATUS_CONST(INVALID_ARGUMENT));
  assert(MODULE_CALL(Network, Address, Parse, ("01.2.3.4", &parsed)) ==
         STATUS_CONST(INVALID_ARGUMENT));
  assert(MODULE_CALL(Network, Address, Parse, ("1:2::3::4", &parsed)) ==
         STATUS_CONST(INVALID_ARGUMENT));

  /* Endpoint Create, Equal, Parse, Format */
  MODULE_CALL(Network, Address, Endpoint, Create,
              (&endpoint, &ipv4Loopback, 8080U));
  assert(endpoint.port == 8080U);
  assert(MODULE_CALL(Network, Address, Equal, (&endpoint.address, &ipv4Loopback)));
  assert(MODULE_CALL(Network, Address, Endpoint, Parse,
                     ("127.0.0.1:8080", &endpoint2)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Network, Address, Endpoint, Equal,
                     (&endpoint, &endpoint2)));
  assert(MODULE_CALL(Network, Address, Endpoint, Format,
                     (&endpoint2, buffer, sizeof(buffer), &length)) ==
         STATUS_CONST(SUCCESS));
  assert(strcmp(buffer, "127.0.0.1:8080") == 0);

  assert(MODULE_CALL(Network, Address, Endpoint, Parse,
                     ("[::1]:443", &endpoint2)) == STATUS_CONST(SUCCESS));
  assert(endpoint2.port == 443U);
  assert(MODULE_CALL(Network, Address, Equal,
                     (&endpoint2.address, &ipv6Loopback)));
  assert(MODULE_CALL(Network, Address, Endpoint, Format,
                     (&endpoint2, buffer, sizeof(buffer), &length)) ==
         STATUS_CONST(SUCCESS));
  assert(strcmp(buffer, "[::1]:443") == 0);
}

/* ========================================================================== */
/* 2. Resolve                                                                 */
/* ========================================================================== */

static void TestResolve(void) {
  MODULE_TYPED(Array, Vector, NetworkAddress) addresses;
  MODULE_ENUM(Network, Error) error = MODULE_CONST(Network, Error, UNKNOWN);
  MODULE_TYPE(Network, Address) expected;

  assert(MODULE_FUNC(Array, Vector, NetworkAddress, Create)(&addresses, 0U) ==
         STATUS_CONST(SUCCESS));

  assert(MODULE_CALL(Network, Resolve, Address, (NULL, "127.0.0.1", &error)) ==
         STATUS_CONST(INVALID_ARGUMENT));
  assert(error == MODULE_CONST(Network, Error, NONE));

  assert(MODULE_CALL(Network, Resolve, Address,
                     (&addresses, NULL, &error)) ==
         STATUS_CONST(INVALID_ARGUMENT));

  assert(MODULE_CALL(Network, Resolve, Address,
                     (&addresses, "127.0.0.1", &error)) ==
         STATUS_CONST(SUCCESS));
  assert(error == MODULE_CONST(Network, Error, NONE));
  assert(addresses.size >= 1U);

  MODULE_CALL(Network, Address, IPv4, Loopback, (&expected));
  assert(MODULE_CALL(Network, Address, Equal, (&addresses.data[0], &expected)));

  MODULE_FUNC(Array, Vector, NetworkAddress, Destroy)(&addresses);
}

/* ========================================================================== */
/* 3. Socket                                                                  */
/* ========================================================================== */

static void TestSocket(void) {
  MODULE_TYPE(Network, Socket) server;
  MODULE_TYPE(Network, Socket) client;
  MODULE_TYPE(Network, Socket) accepted;
  MODULE_TYPE(Network, Address) loopback;
  MODULE_TYPE(Network, Endpoint) bindEndpoint;
  MODULE_TYPE(Network, Endpoint) peerEndpoint;
  MODULE_ENUM(Network, Error) error = MODULE_CONST(Network, Error, NONE);

  MODULE_FUNC(Network, Socket, Reset)(&server);
  MODULE_FUNC(Network, Socket, Reset)(&client);
  MODULE_FUNC(Network, Socket, Reset)(&accepted);

  MODULE_CALL(Network, Address, IPv4, Loopback, (&loopback));
  MODULE_CALL(Network, Address, Endpoint, Create,
              (&bindEndpoint, &loopback, 0U));

  /* Invalid handle guard checks */
  {
    char buf[4];
    size_t n = 0U;
    assert(MODULE_CALL(Network, Socket, Bind,
                       (&server, &bindEndpoint, &error)) ==
           STATUS_CONST(GENERIC_ERROR));
    assert(error == MODULE_CONST(Network, Error, NOT_CONNECTED));
    assert(MODULE_CALL(Network, Socket, Send,
                       (&server, "x", 1U, &n, &error)) ==
           STATUS_CONST(GENERIC_ERROR));
    assert(error == MODULE_CONST(Network, Error, NOT_CONNECTED));
    assert(MODULE_CALL(Network, Socket, Receive,
                       (&server, buf, sizeof(buf), &n, &error)) ==
           STATUS_CONST(GENERIC_ERROR));
    assert(error == MODULE_CONST(Network, Error, NOT_CONNECTED));
  }

  assert(MODULE_CALL(Network, Socket, Create,
                     (&server, MODULE_CONST(Network, SocketFamily, IPV4),
                      MODULE_CONST(Network, SocketKind, STREAM),
                      MODULE_CONST(Network, SocketProtocol, UDP), &error)) ==
         STATUS_CONST(INVALID_ARGUMENT));

  assert(MODULE_CALL(Network, Socket, Create,
                     (&server, MODULE_CONST(Network, SocketFamily, IPV4),
                      MODULE_CONST(Network, SocketKind, STREAM),
                      MODULE_CONST(Network, SocketProtocol, TCP), &error)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Network, Socket, SetReuseAddress,
                     (&server, true, &error)) == STATUS_CONST(SUCCESS));

  assert(MODULE_CALL(Network, Socket, Bind,
                     (&server, &bindEndpoint, &error)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Network, Socket, Listen, (&server, 8, &error)) ==
         STATUS_CONST(SUCCESS));

  {
    struct sockaddr_storage native;
    MODULE_ITYPE(Network, SocketLength) len =
        (MODULE_ITYPE(Network, SocketLength))sizeof(native);
    MODULE_TYPE(Network, Endpoint) actualEndpoint = {0};
    assert(COSMERON_MACRO_INTERNAL_NETWORK_SOCKET_GETSOCKNAME(
               server.handle, (struct sockaddr *)&native, &len) == 0);
    assert(MODULE_IFUNC(Network, Socket, EndpointFromNative)(
        (struct sockaddr *)&native, &actualEndpoint));
    bindEndpoint.port = actualEndpoint.port;
  }

  assert(MODULE_CALL(Network, Socket, Create,
                     (&client, MODULE_CONST(Network, SocketFamily, IPV4),
                      MODULE_CONST(Network, SocketKind, STREAM),
                      MODULE_CONST(Network, SocketProtocol, TCP), &error)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Network, Socket, SetNoDelay,
                     (&client, true, &error)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Network, Socket, SetKeepAlive,
                     (&client, true, &error)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Network, Socket, Connect,
                     (&client, &bindEndpoint, &error)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Network, Socket, Accept,
                     (&server, &accepted, &peerEndpoint, &error)) ==
         STATUS_CONST(SUCCESS));

  {
    const char payload[] = "ping";
    char buffer[16] = {0};
    size_t sent = 0U;
    size_t received = 0U;

    assert(MODULE_CALL(Network, Socket, Send,
                       (&client, payload, 4U, &sent, &error)) ==
           STATUS_CONST(SUCCESS));
    assert(sent == 4U);
    assert(MODULE_CALL(Network, Socket, Receive,
                       (&accepted, buffer, sizeof(buffer), &received, &error)) ==
           STATUS_CONST(SUCCESS));
    assert(received == 4U);
    assert(memcmp(buffer, "ping", 4U) == 0);
  }

  assert(MODULE_CALL(Network, Socket, Shutdown,
                     (&client, MODULE_CONST(Network, SocketShutdown, WRITE),
                      &error)) == STATUS_CONST(SUCCESS));

  MODULE_CALL(Network, Socket, Close, (&accepted));
  MODULE_CALL(Network, Socket, Close, (&client));
  MODULE_CALL(Network, Socket, Close, (&server));
}

/* ========================================================================== */
/* 4. Connection & Listener (Blocking, Non-Blocking, Timeouts, Reconnect)     */
/* ========================================================================== */

static void TestConnectionAndListener(void) {
  MODULE_TYPE(Network, Listener) listener;
  MODULE_TYPE(Network, Connection) client;
  MODULE_TYPE(Network, Connection) serverSide;
  MODULE_TYPE(Network, Address) loopback;
  MODULE_TYPE(Network, Endpoint) listenEndpoint;
  MODULE_TYPE(Network, Endpoint) boundEndpoint;
  MODULE_TYPE(Network, Endpoint) localEp;
  MODULE_TYPE(Network, Endpoint) remoteEp;
  MODULE_ENUM(Network, ConnectionState) state;
  MODULE_ENUM(Network, Error) error = MODULE_CONST(Network, Error, NONE);
  MODULE_TYPE(Chrono, Span) timeout;

  assert(MODULE_CALL(Network, Listener, Create, (&listener)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Network, Connection, Create, (&client)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Network, Connection, Create, (&serverSide)) ==
         STATUS_CONST(SUCCESS));

  /* Argument validation */
  assert(MODULE_CALL(Network, Connection, Connect,
                     (NULL, "127.0.0.1", 80U, &error)) ==
         STATUS_CONST(INVALID_ARGUMENT));
  assert(MODULE_CALL(Network, Connection, Connect,
                     (&client, NULL, 80U, &error)) ==
         STATUS_CONST(INVALID_ARGUMENT));
  assert(MODULE_CALL(Network, Connection, Read,
                     (&client, NULL, 4U, NULL, &error)) ==
         STATUS_CONST(INVALID_ARGUMENT));
  assert(MODULE_CALL(Network, Connection, Write,
                     (&client, NULL, 4U, NULL, &error)) ==
         STATUS_CONST(INVALID_ARGUMENT));

  MODULE_CALL(Network, Address, IPv4, Loopback, (&loopback));
  MODULE_CALL(Network, Address, Endpoint, Create,
              (&listenEndpoint, &loopback, 0U));
  assert(MODULE_CALL(Network, Listener, ListenAt,
                     (&listener, &listenEndpoint, &error)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Network, Listener, LocalEndpoint,
                     (&listener, &boundEndpoint)) == STATUS_CONST(SUCCESS));
  assert(boundEndpoint.port != 0U);

  /* Non-blocking Listener Accept returns WOULD_BLOCK when queue is empty */
  assert(MODULE_CALL(Network, Listener, SetBlocking,
                     (&listener, false, &error)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Network, Listener, Accept,
                     (&listener, &serverSide, &error)) ==
         STATUS_CONST(GENERIC_ERROR));
  assert(error == MODULE_CONST(Network, Error, WOULD_BLOCK));
  assert(MODULE_CALL(Network, Listener, SetBlocking,
                     (&listener, true, &error)) == STATUS_CONST(SUCCESS));

  assert(MODULE_FUNC(Chrono, Math, FromSeconds)(5, &timeout) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Network, Connection, ConnectFor,
                     (&client, "127.0.0.1", boundEndpoint.port, timeout,
                      &error)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Network, Connection, SetNoDelay,
                     (&client, true, &error)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Network, Connection, SetKeepAlive,
                     (&client, true, &error)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Network, Connection, State, (&client, &state)) ==
         STATUS_CONST(SUCCESS));
  assert(state == MODULE_CONST(Network, ConnectionState, CONNECTED));
  assert(MODULE_CALL(Network, Connection, LocalEndpoint,
                     (&client, &localEp)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Network, Connection, RemoteEndpoint,
                     (&client, &remoteEp)) == STATUS_CONST(SUCCESS));
  assert(remoteEp.port == boundEndpoint.port);

  assert(MODULE_CALL(Network, Listener, Accept,
                     (&listener, &serverSide, &error)) ==
         STATUS_CONST(SUCCESS));

  /* ReadFor timeout check before data arrives */
  {
    char buf[8];
    size_t n = 0U;
    MODULE_TYPE(Chrono, Span) shortTimeout;
    assert(MODULE_FUNC(Chrono, Math, FromMilliseconds)(10, &shortTimeout) ==
           STATUS_CONST(SUCCESS));
    assert(MODULE_CALL(Network, Connection, ReadFor,
                       (&serverSide, buf, sizeof(buf), shortTimeout, &n,
                        &error)) == STATUS_CONST(GENERIC_ERROR));
    assert(error == MODULE_CONST(Network, Error, TIMEOUT));
  }

  /* WriteFor + ReadFor */
  {
    const char timedMsg[] = "timed";
    char timedBuf[8] = {0};
    size_t sent = 0U;
    size_t got = 0U;
    MODULE_TYPE(Chrono, Span) ioTimeout;
    assert(MODULE_FUNC(Chrono, Math, FromMilliseconds)(500, &ioTimeout) ==
           STATUS_CONST(SUCCESS));
    assert(MODULE_CALL(Network, Connection, WriteFor,
                       (&client, timedMsg, 5U, ioTimeout, &sent, &error)) ==
           STATUS_CONST(SUCCESS));
    assert(sent == 5U);
    assert(MODULE_CALL(Network, Connection, ReadFor,
                       (&serverSide, timedBuf, sizeof(timedBuf), ioTimeout,
                        &got, &error)) == STATUS_CONST(SUCCESS));
    assert(got == 5U);
    assert(memcmp(timedBuf, "timed", 5U) == 0);
  }

  /* WriteAll & ReadExact */
  {
    const char message[] = "hello-cosmeron";
    char received[32] = {0};
    assert(MODULE_CALL(Network, Connection, WriteAll,
                       (&client, message, sizeof(message) - 1U, &error)) ==
           STATUS_CONST(SUCCESS));
    assert(MODULE_CALL(Network, Connection, ReadExact,
                       (&serverSide, received, sizeof(message) - 1U,
                        &error)) == STATUS_CONST(SUCCESS));
    assert(memcmp(received, message, sizeof(message) - 1U) == 0);
  }

  /* Non-blocking WOULD_BLOCK check */
  {
    char buf[8];
    size_t n = 0U;
    assert(MODULE_CALL(Network, Connection, SetBlocking,
                       (&serverSide, false, &error)) ==
           STATUS_CONST(SUCCESS));
    assert(MODULE_CALL(Network, Connection, Read,
                       (&serverSide, buf, sizeof(buf), &n, &error)) ==
           STATUS_CONST(GENERIC_ERROR));
    assert(error == MODULE_CONST(Network, Error, WOULD_BLOCK));
    assert(MODULE_CALL(Network, Connection, State, (&serverSide, &state)) ==
           STATUS_CONST(SUCCESS));
    assert(state == MODULE_CONST(Network, ConnectionState, CONNECTED));
  }

  /* Reconnect and reuse serverSide directly without leak */
  assert(MODULE_CALL(Network, Connection, Reconnect, (&client, &error)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Network, Listener, Accept,
                     (&listener, &serverSide, &error)) ==
         STATUS_CONST(SUCCESS));

  MODULE_CALL(Network, Connection, Destroy, (&serverSide));
  MODULE_CALL(Network, Connection, Destroy, (&client));
  MODULE_CALL(Network, Listener, Close, (&listener));

  /* Dual-stack Listener_Listen(0) */
  {
    MODULE_TYPE(Network, Listener) dualListener;
    MODULE_TYPE(Network, Endpoint) dualEp;
    assert(MODULE_CALL(Network, Listener, Create, (&dualListener)) ==
           STATUS_CONST(SUCCESS));
    assert(MODULE_CALL(Network, Listener, Listen, (&dualListener, 0U, &error)) ==
           STATUS_CONST(SUCCESS));
    assert(MODULE_CALL(Network, Listener, LocalEndpoint,
                       (&dualListener, &dualEp)) == STATUS_CONST(SUCCESS));
    assert(dualEp.port != 0U);
    MODULE_CALL(Network, Listener, Close, (&dualListener));
  }
}

/* ========================================================================== */
/* 5. Datagram                                                                */
/* ========================================================================== */

static void TestDatagram(void) {
  MODULE_TYPE(Network, Datagram) receiver;
  MODULE_TYPE(Network, Datagram) sender;
  MODULE_TYPE(Network, Address) loopback;
  MODULE_TYPE(Network, Endpoint) receiverBind;
  MODULE_TYPE(Network, Endpoint) receiverActual;
  MODULE_TYPE(Network, Endpoint) senderBind;
  MODULE_TYPE(Network, Endpoint) senderActual;
  MODULE_TYPE(Network, Endpoint) peerOut;
  MODULE_TYPE(Network, Endpoint) fromEndpoint;
  MODULE_ENUM(Network, Error) error = MODULE_CONST(Network, Error, NONE);

  assert(MODULE_CALL(Network, Datagram, Create, (&receiver)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Network, Datagram, Create, (&sender)) ==
         STATUS_CONST(SUCCESS));

  assert(MODULE_CALL(Network, Datagram, Send,
                     (&sender, "x", 1U, NULL, &error)) ==
         STATUS_CONST(INVALID_ARGUMENT));
  assert(!MODULE_CALL(Network, Datagram, HasPeer, (&sender)));

  MODULE_CALL(Network, Address, IPv4, Loopback, (&loopback));
  MODULE_CALL(Network, Address, Endpoint, Create,
              (&receiverBind, &loopback, 0U));
  assert(MODULE_CALL(Network, Datagram, Bind,
                     (&receiver, &receiverBind, &error)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Network, Datagram, LocalEndpoint,
                     (&receiver, &receiverActual)) == STATUS_CONST(SUCCESS));
  assert(receiverActual.port != 0U);

  {
    const char dgram[] = "udp-test";
    char buf[32] = {0};
    size_t sent = 0U;
    size_t received = 0U;

    assert(MODULE_CALL(Network, Datagram, SendTo,
                       (&sender, &receiverActual, dgram, sizeof(dgram) - 1U,
                        &sent, &error)) == STATUS_CONST(SUCCESS));
    assert(sent == sizeof(dgram) - 1U);

    assert(MODULE_CALL(Network, Datagram, ReceiveFrom,
                       (&receiver, buf, sizeof(buf), &fromEndpoint, &received,
                        &error)) == STATUS_CONST(SUCCESS));
    assert(received == sizeof(dgram) - 1U);
    assert(memcmp(buf, dgram, sizeof(dgram) - 1U) == 0);
  }

  /* Connected datagram via SetPeer / Send / Receive (including 0-byte UDP) */
  MODULE_CALL(Network, Datagram, Close, (&sender));
  MODULE_CALL(Network, Address, Endpoint, Create, (&senderBind, &loopback, 0U));
  assert(MODULE_CALL(Network, Datagram, Bind,
                     (&sender, &senderBind, &error)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Network, Datagram, LocalEndpoint,
                     (&sender, &senderActual)) == STATUS_CONST(SUCCESS));

  assert(MODULE_CALL(Network, Datagram, SetPeer,
                     (&sender, &receiverActual, &error)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Network, Datagram, SetPeer,
                     (&receiver, &senderActual, &error)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Network, Datagram, HasPeer, (&sender)));
  assert(MODULE_CALL(Network, Datagram, PeerEndpoint, (&sender, &peerOut)) ==
         STATUS_CONST(SUCCESS));
  assert(peerOut.port == receiverActual.port);

  {
    const char dgram2[] = "udp-peer";
    char buf2[32] = {0};
    size_t sent = 0U;
    size_t received = 0U;
    assert(MODULE_CALL(Network, Datagram, Send,
                       (&sender, dgram2, sizeof(dgram2) - 1U, &sent,
                        &error)) == STATUS_CONST(SUCCESS));
    assert(MODULE_CALL(Network, Datagram, Receive,
                       (&receiver, buf2, sizeof(buf2), &received, &error)) ==
           STATUS_CONST(SUCCESS));
    assert(received == sizeof(dgram2) - 1U);
    assert(memcmp(buf2, dgram2, sizeof(dgram2) - 1U) == 0);

    /* 0-byte UDP datagram must succeed with received == 0U */
    sent = 99U;
    received = 99U;
    assert(MODULE_CALL(Network, Datagram, Send,
                       (&sender, "", 0U, &sent, &error)) ==
           STATUS_CONST(SUCCESS));
    assert(sent == 0U);
    assert(MODULE_CALL(Network, Datagram, Receive,
                       (&receiver, buf2, sizeof(buf2), &received, &error)) ==
           STATUS_CONST(SUCCESS));
    assert(received == 0U);
  }

  assert(MODULE_CALL(Network, Datagram, ClearPeer, (&sender, &error)) ==
         STATUS_CONST(SUCCESS));
  assert(!MODULE_CALL(Network, Datagram, HasPeer, (&sender)));

  MODULE_CALL(Network, Datagram, Close, (&sender));
  MODULE_CALL(Network, Datagram, Close, (&receiver));
}

/* ========================================================================== */
/* 6. Poller                                                                  */
/* ========================================================================== */

static void TestPoller(void) {
  MODULE_TYPE(Network, Poller) poller;
  MODULE_TYPE(Network, Listener) listener;
  MODULE_TYPE(Network, Connection) client;
  MODULE_TYPE(Network, Connection) accepted;
  MODULE_TYPE(Network, Datagram) dgramRecv;
  MODULE_TYPE(Network, Datagram) dgramSend;
  MODULE_TYPE(Network, Address) loopback;
  MODULE_TYPE(Network, Endpoint) listenEp;
  MODULE_TYPE(Network, Endpoint) boundEp;
  MODULE_TYPE(Network, Endpoint) dgramBind;
  MODULE_TYPE(Network, Endpoint) dgramEp;
  MODULE_TYPED(Array, Vector, NetworkPollEvent) events;
  MODULE_ENUM(Network, Error) error = MODULE_CONST(Network, Error, NONE);
  uint64_t listenerHandle = 0U;
  uint64_t connHandle = 0U;
  uint64_t dgramHandle = 0U;
  int tagListener = 1;
  int tagConn = 2;
  int tagDgram = 3;

  assert(MODULE_CALL(Network, Poller, Create, (&poller)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Network, Listener, Create, (&listener)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Network, Connection, Create, (&client)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Network, Connection, Create, (&accepted)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Network, Datagram, Create, (&dgramRecv)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Network, Datagram, Create, (&dgramSend)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Array, Vector, NetworkPollEvent, Create)(&events, 0U) ==
         STATUS_CONST(SUCCESS));

  /* Unknown handle checks */
  assert(MODULE_CALL(Network, Poller, Remove, (&poller, 9999U, &error)) ==
         STATUS_CONST(NOT_FOUND));
  assert(MODULE_CALL(Network, Poller, Watch,
                     (&poller, 9999U,
                      MODULE_CONST(Network, PollEventFlag, READ), &error)) ==
         STATUS_CONST(NOT_FOUND));

  /* Empty poller wait returns immediately with 0 events */
  assert(MODULE_CALL(Network, Poller, Wait, (&poller, &events, &error)) ==
         STATUS_CONST(SUCCESS));
  assert(events.size == 0U);

  MODULE_CALL(Network, Address, IPv4, Loopback, (&loopback));
  MODULE_CALL(Network, Address, Endpoint, Create, (&listenEp, &loopback, 0U));
  assert(MODULE_CALL(Network, Listener, ListenAt,
                     (&listener, &listenEp, &error)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Network, Listener, LocalEndpoint,
                     (&listener, &boundEp)) == STATUS_CONST(SUCCESS));

  assert(MODULE_CALL(Network, Poller, AddListener,
                     (&poller, &listener,
                      MODULE_CONST(Network, PollEventFlag, ACCEPT),
                      &tagListener, &listenerHandle, &error)) ==
         STATUS_CONST(SUCCESS));
  assert(listenerHandle != 0U);

  /* Timeout with no pending connection */
  {
    MODULE_TYPE(Chrono, Span) shortTimeout;
    assert(MODULE_FUNC(Chrono, Math, FromMilliseconds)(10, &shortTimeout) ==
           STATUS_CONST(SUCCESS));
    assert(MODULE_CALL(Network, Poller, WaitFor,
                       (&poller, &events, shortTimeout, &error)) ==
           STATUS_CONST(SUCCESS));
    assert(events.size == 0U);
  }

  /* Connect and observe ACCEPT on listener */
  assert(MODULE_CALL(Network, Connection, Connect,
                     (&client, "127.0.0.1", boundEp.port, &error)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Network, Poller, Wait, (&poller, &events, &error)) ==
         STATUS_CONST(SUCCESS));
  assert(events.size == 1U);
  assert(MODULE_CALL(Network, PollEvent, Has,
                     (&events.data[0],
                      MODULE_CONST(Network, PollEventFlag, ACCEPT))));
  {
    void *ud = NULL;
    MODULE_TYPE(Network, Listener) *evListener = NULL;
    assert(MODULE_CALL(Network, PollEvent, UserData, (&events.data[0], &ud)) ==
           STATUS_CONST(SUCCESS));
    assert(ud == &tagListener);
    assert(MODULE_CALL(Network, PollEvent, Listener,
                       (&events.data[0], &evListener)) ==
           STATUS_CONST(SUCCESS));
    assert(evListener == &listener);
  }

  assert(MODULE_CALL(Network, Listener, Accept,
                     (&listener, &accepted, &error)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Network, Poller, Remove,
                     (&poller, listenerHandle, &error)) ==
         STATUS_CONST(SUCCESS));

  assert(MODULE_CALL(Network, Poller, AddConnection,
                     (&poller, &accepted,
                      MODULE_CONST(Network, PollEventFlag, READ) |
                          MODULE_CONST(Network, PollEventFlag, CLOSE),
                      &tagConn, &connHandle, &error)) ==
         STATUS_CONST(SUCCESS));

  /* Also test Datagram READ in Poller */
  MODULE_CALL(Network, Address, Endpoint, Create, (&dgramBind, &loopback, 0U));
  assert(MODULE_CALL(Network, Datagram, Bind,
                     (&dgramRecv, &dgramBind, &error)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Network, Datagram, LocalEndpoint,
                     (&dgramRecv, &dgramEp)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Network, Poller, AddDatagram,
                     (&poller, &dgramRecv,
                      MODULE_CONST(Network, PollEventFlag, READ), &tagDgram,
                      &dgramHandle, &error)) == STATUS_CONST(SUCCESS));
  {
    size_t sent = 0U;
    assert(MODULE_CALL(Network, Datagram, SendTo,
                       (&dgramSend, &dgramEp, "hi", 2U, &sent, &error)) ==
           STATUS_CONST(SUCCESS));
    assert(sent == 2U);
  }
  assert(MODULE_CALL(Network, Poller, Wait, (&poller, &events, &error)) ==
         STATUS_CONST(SUCCESS));
  assert(events.size == 1U);
  {
    MODULE_TYPE(Network, Datagram) *evDgram = NULL;
    char buf[8] = {0};
    size_t got = 0U;
    assert(MODULE_CALL(Network, PollEvent, Datagram,
                       (&events.data[0], &evDgram)) == STATUS_CONST(SUCCESS));
    assert(evDgram == &dgramRecv);
    assert(MODULE_CALL(Network, Datagram, ReceiveFrom,
                       (&dgramRecv, buf, sizeof(buf), NULL, &got, &error)) ==
           STATUS_CONST(SUCCESS));
    assert(got == 2U);
  }
  assert(MODULE_CALL(Network, Poller, Remove,
                     (&poller, dgramHandle, &error)) == STATUS_CONST(SUCCESS));

  assert(MODULE_CALL(Network, Connection, WriteAll,
                     (&client, "abc", 3U, &error)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Network, Poller, Wait, (&poller, &events, &error)) ==
         STATUS_CONST(SUCCESS));
  assert(events.size == 1U);
  assert(MODULE_CALL(Network, PollEvent, Has,
                     (&events.data[0],
                      MODULE_CONST(Network, PollEventFlag, READ))));
  {
    MODULE_TYPE(Network, Connection) *evConn = NULL;
    assert(MODULE_CALL(Network, PollEvent, Connection,
                       (&events.data[0], &evConn)) == STATUS_CONST(SUCCESS));
    assert(evConn == &accepted);
  }

  /* Drain and watch WRITE */
  {
    char drain[8];
    size_t got = 0U;
    assert(MODULE_CALL(Network, Connection, Read,
                       (&accepted, drain, sizeof(drain), &got, &error)) ==
           STATUS_CONST(SUCCESS));
    assert(got == 3U);
  }
  assert(MODULE_CALL(Network, Poller, Watch,
                     (&poller, connHandle,
                      MODULE_CONST(Network, PollEventFlag, WRITE), &error)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Network, Poller, Wait, (&poller, &events, &error)) ==
         STATUS_CONST(SUCCESS));
  assert(events.size == 1U);
  assert(MODULE_CALL(Network, PollEvent, Has,
                     (&events.data[0],
                      MODULE_CONST(Network, PollEventFlag, WRITE))));

  /* Close client and observe CLOSE on accepted */
  assert(MODULE_CALL(Network, Poller, Watch,
                     (&poller, connHandle,
                      MODULE_CONST(Network, PollEventFlag, CLOSE), &error)) ==
         STATUS_CONST(SUCCESS));
  MODULE_CALL(Network, Connection, Destroy, (&client));
  assert(MODULE_CALL(Network, Poller, Wait, (&poller, &events, &error)) ==
         STATUS_CONST(SUCCESS));
  assert(events.size == 1U);
  assert(MODULE_CALL(Network, PollEvent, Has,
                     (&events.data[0],
                      MODULE_CONST(Network, PollEventFlag, CLOSE))));

  MODULE_FUNC(Array, Vector, NetworkPollEvent, Destroy)(&events);
  MODULE_CALL(Network, Poller, Destroy, (&poller));
  MODULE_CALL(Network, Datagram, Close, (&dgramSend));
  MODULE_CALL(Network, Datagram, Close, (&dgramRecv));
  MODULE_CALL(Network, Connection, Destroy, (&accepted));
  MODULE_CALL(Network, Listener, Close, (&listener));
}

/* ========================================================================== */
/* 7. IPv6 Loopback (graceful skip if host lacks IPv6 loopback)               */
/* ========================================================================== */

static void TestIPv6(void) {
  MODULE_TYPE(Network, Listener) listener;
  MODULE_TYPE(Network, Connection) client;
  MODULE_TYPE(Network, Connection) accepted;
  MODULE_TYPE(Network, Address) ipv6Loopback;
  MODULE_TYPE(Network, Endpoint) listenEp;
  MODULE_TYPE(Network, Endpoint) boundEp;
  MODULE_ENUM(Network, Error) error = MODULE_CONST(Network, Error, NONE);

  assert(MODULE_CALL(Network, Listener, Create, (&listener)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Network, Connection, Create, (&client)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Network, Connection, Create, (&accepted)) ==
         STATUS_CONST(SUCCESS));

  MODULE_CALL(Network, Address, IPv6, Loopback, (&ipv6Loopback));
  MODULE_CALL(Network, Address, Endpoint, Create,
              (&listenEp, &ipv6Loopback, 0U));

  if (MODULE_CALL(Network, Listener, ListenAt,
                  (&listener, &listenEp, &error)) != STATUS_CONST(SUCCESS)) {
    printf("[Network] IPv6 loopback unavailable, skipping IPv6 test.\n");
    MODULE_CALL(Network, Connection, Destroy, (&accepted));
    MODULE_CALL(Network, Connection, Destroy, (&client));
    MODULE_CALL(Network, Listener, Close, (&listener));
    return;
  }

  assert(MODULE_CALL(Network, Listener, LocalEndpoint,
                     (&listener, &boundEp)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Network, Connection, Connect,
                     (&client, "::1", boundEp.port, &error)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Network, Listener, Accept,
                     (&listener, &accepted, &error)) == STATUS_CONST(SUCCESS));

  {
    const char msg[] = "v6";
    char buf[8] = {0};
    assert(MODULE_CALL(Network, Connection, WriteAll,
                       (&client, msg, 2U, &error)) == STATUS_CONST(SUCCESS));
    assert(MODULE_CALL(Network, Connection, ReadExact,
                       (&accepted, buf, 2U, &error)) == STATUS_CONST(SUCCESS));
    assert(memcmp(buf, "v6", 2U) == 0);
  }

  MODULE_CALL(Network, Connection, Destroy, (&accepted));
  MODULE_CALL(Network, Connection, Destroy, (&client));
  MODULE_CALL(Network, Listener, Close, (&listener));
}

int main(void) {
  TestAddress();
  TestResolve();
  TestSocket();
  TestConnectionAndListener();
  TestDatagram();
  TestPoller();
  TestIPv6();

  printf("Network tests passed!\n");
  return 0;
}
