#if !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif

#include "../../Cosmeron/Modules/Concurrency/Thread/Thread.h"
#include "../../Cosmeron/Modules/Protocol/Protocol.h"
#include "../../Cosmeron/Modules/Random/Engine/Xoshiro.h"
#include "../../Cosmeron/Modules/Test/Test.h"

#include <stdio.h>
#include <string.h>

/* ========================================================================== */
/* Helper                                                                     */
/* ========================================================================== */

static MODULE_TYPE(Text, View8) ViewStr(const char *s) {
  return (MODULE_TYPE(Text, View8)){s, strlen(s)};
}

/* ========================================================================== */
/* SHA-1 Official Test Vectors (FIPS 180-4)                                   */
/* ========================================================================== */

static void CaseSHA1Vectors(MODULE_TYPE(Test, Context) *ctx, void *context) {
  (void)context;
  MODULE_TYPE(Security, Digest) d;
  char hex[41];

  TEST_EXPECT_STATUS_OK(ctx,
                        MODULE_FUNC(Security, SHA1, Compute)("", 0U, &d));
  TEST_EXPECT_EQ_U64(ctx, d.length, 20U);
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Security, Digest, ToHex)(&d, hex, sizeof(hex), false));
  TEST_EXPECT_TRUE(ctx, strcmp(hex, "da39a3ee5e6b4b0d3255bfef95601890afd80709") ==
                            0);

  TEST_EXPECT_STATUS_OK(ctx,
                        MODULE_FUNC(Security, SHA1, Compute)("abc", 3U, &d));
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Security, Digest, ToHex)(&d, hex, sizeof(hex), false));
  TEST_EXPECT_TRUE(ctx, strcmp(hex, "a9993e364706816aba3e25717850c26c9cd0d89d") ==
                            0);

  const char *msg448 =
      "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq";
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Security, SHA1, Compute)(msg448, strlen(msg448), &d));
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Security, Digest, ToHex)(&d, hex, sizeof(hex), false));
  TEST_EXPECT_TRUE(ctx, strcmp(hex, "84983e441c3bd26ebaae4aa1f95129e5e54670f1") ==
                            0);
}

/* ========================================================================== */
/* HTTP Message & Headers                                                     */
/* ========================================================================== */

static void CaseHttpMessageAndHeaders(MODULE_TYPE(Test, Context) *ctx,
                                      void *context) {
  (void)context;
  TEST_EXPECT_EQ_U64(
      ctx, MODULE_FUNC(Protocol, HttpMessage, ParseMethod)(ViewStr("GET")),
      MODULE_CONST(Protocol, HttpMethod, GET));
  TEST_EXPECT_EQ_U64(
      ctx, MODULE_FUNC(Protocol, HttpMessage, ParseMethod)(ViewStr("POST")),
      MODULE_CONST(Protocol, HttpMethod, POST));
  TEST_EXPECT_EQ_U64(
      ctx, MODULE_FUNC(Protocol, HttpMessage, ParseMethod)(ViewStr("FOO")),
      MODULE_CONST(Protocol, HttpMethod, CUSTOM));
  TEST_EXPECT_TRUE(
      ctx, strcmp(MODULE_FUNC(Protocol, HttpMessage, ReasonPhrase)(101U),
                  "Switching Protocols") == 0);
  TEST_EXPECT_TRUE(
      ctx, strcmp(MODULE_FUNC(Protocol, HttpMessage, ReasonPhrase)(404U),
                  "Not Found") == 0);

  MODULE_TYPE(Protocol, HttpHeader) storage[8];
  MODULE_TYPE(Protocol, HttpHeaders) hdrs;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Protocol, HttpHeaders, InitStatic)(&hdrs, storage, 8U));
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Protocol, HttpHeaders, Add)(&hdrs, ViewStr("Host"),
                                                   ViewStr("example.com")));
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Protocol, HttpHeaders, Add)(
               &hdrs, ViewStr("Connection"), ViewStr("keep-alive, Upgrade")));
  TEST_EXPECT_EQ_U64(ctx, MODULE_FUNC(Protocol, HttpHeaders, Count)(&hdrs), 2U);

  MODULE_TYPE(Text, View8) val;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Protocol, HttpHeaders, Get)(&hdrs, ViewStr("host"),
                                                   &val));
  TEST_EXPECT_EQ_U64(ctx, val.size, 11U);
  TEST_EXPECT_TRUE(ctx, memcmp(val.data, "example.com", 11U) == 0);
  TEST_EXPECT_TRUE(ctx, MODULE_FUNC(Protocol, HttpHeaders, HasToken)(
                            &hdrs, ViewStr("connection"), ViewStr("upgrade")));
  TEST_EXPECT_FALSE(ctx, MODULE_FUNC(Protocol, HttpHeaders, HasToken)(
                             &hdrs, ViewStr("connection"), ViewStr("close")));

  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Protocol, HttpHeaders, Set)(&hdrs, ViewStr("HOST"),
                                                   ViewStr("cosmeron.dev")));
  TEST_EXPECT_EQ_U64(ctx, MODULE_FUNC(Protocol, HttpHeaders, Count)(&hdrs), 2U);
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Protocol, HttpHeaders, Get)(&hdrs, ViewStr("Host"),
                                                   &val));
  TEST_EXPECT_TRUE(ctx, memcmp(val.data, "cosmeron.dev", 12U) == 0);

  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Protocol, HttpHeaders, Remove)(&hdrs, ViewStr("host")));
  TEST_EXPECT_EQ_U64(ctx, MODULE_FUNC(Protocol, HttpHeaders, Count)(&hdrs), 1U);
  TEST_EXPECT_FALSE(
      ctx, MODULE_FUNC(Protocol, HttpHeaders, Contains)(&hdrs, ViewStr("host")));
}

/* ========================================================================== */
/* HTTP Parser & Chunk Decoder                                                */
/* ========================================================================== */

static void CaseHttpParserAndSecurity(MODULE_TYPE(Test, Context) *ctx,
                                      void *context) {
  (void)context;
  MODULE_TYPE(Protocol, HttpParser) parser;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Protocol, HttpParser, Create)(&parser, NULL));

  MODULE_TYPE(Protocol, HttpHeader) storage[16];
  MODULE_TYPE(Protocol, HttpHeaders) hdrs;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Protocol, HttpHeaders, InitStatic)(&hdrs, storage, 16U));

  const char *rawReq =
      "POST /api/items?a=1 HTTP/1.1\r\n"
      "Host: localhost:8080\r\n"
      "Content-Length: 5\r\n"
      "Content-Type: text/plain\r\n"
      "\r\n"
      "hello";
  size_t rawLen = strlen(rawReq);
  MODULE_TYPE(Protocol, HttpRequestHead) req;
  size_t consumed = 0U;

  /* Incremental 1-byte-at-a-time check */
  for (size_t i = 1U; i < rawLen - 5U; ++i) {
    OPSTATUS ist = MODULE_FUNC(Protocol, HttpParser, ParseRequestHead)(
        &parser, rawReq, i, &req, &hdrs, &consumed);
    TEST_EXPECT_EQ_U64(ctx, ist, STATUS_CONST(INCOMPLETE_SEQUENCE));
  }
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Protocol, HttpParser, ParseRequestHead)(
               &parser, rawReq, rawLen, &req, &hdrs, &consumed));
  TEST_EXPECT_EQ_U64(ctx, req.method, MODULE_CONST(Protocol, HttpMethod, POST));
  TEST_EXPECT_EQ_U64(ctx, req.version,
                     MODULE_CONST(Protocol, HttpVersion, HTTP_1_1));
  TEST_EXPECT_TRUE(ctx, req.hasContentLength);
  TEST_EXPECT_EQ_U64(ctx, req.contentLength, 5U);
  TEST_EXPECT_TRUE(ctx, req.keepAlive);
  TEST_EXPECT_TRUE(ctx, memcmp(rawReq + consumed, "hello", 5U) == 0);

  /* Anti-smuggling: TE + CL */
  const char *smuggle1 =
      "POST / HTTP/1.1\r\n"
      "Transfer-Encoding: chunked\r\n"
      "Content-Length: 4\r\n"
      "\r\n";
  TEST_EXPECT_EQ_U64(
      ctx,
      MODULE_FUNC(Protocol, HttpParser, ParseRequestHead)(
          &parser, smuggle1, strlen(smuggle1), &req, &hdrs, &consumed),
      STATUS_CONST(INVALID_SEQUENCE));

  /* Anti-smuggling: conflicting duplicate Content-Length */
  const char *smuggle2 =
      "POST / HTTP/1.1\r\n"
      "Content-Length: 4\r\n"
      "Content-Length: 10\r\n"
      "\r\n";
  TEST_EXPECT_EQ_U64(
      ctx,
      MODULE_FUNC(Protocol, HttpParser, ParseRequestHead)(
          &parser, smuggle2, strlen(smuggle2), &req, &hdrs, &consumed),
      STATUS_CONST(INVALID_SEQUENCE));

  /* Bare LF rejection */
  const char *bareLf = "GET / HTTP/1.1\nHost: x\r\n\r\n";
  TEST_EXPECT_EQ_U64(
      ctx,
      MODULE_FUNC(Protocol, HttpParser, ParseRequestHead)(
          &parser, bareLf, strlen(bareLf), &req, &hdrs, &consumed),
      STATUS_CONST(INVALID_SEQUENCE));

  /* Chunked decoder with extension and trailer */
  const char *chunked =
      "5;ext=1\r\nhello\r\n6\r\n world\r\n0\r\nX-Trailer: ok\r\n\r\n";
  MODULE_TYPE(Protocol, HttpChunkDecoder) dec;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Protocol, HttpChunkDecoder, Create)(&dec, 1024ULL));
  char out[64];
  size_t outLen = 0U;
  size_t off = 0U;
  size_t totalLen = strlen(chunked);
  bool finished = false;
  while (!finished && off <= totalLen) {
    MODULE_TYPE(Text, View8) piece = {NULL, 0U};
    size_t used = 0U;
    OPSTATUS dst = MODULE_FUNC(Protocol, HttpChunkDecoder, Decode)(
        &dec, (const uint8_t *)(chunked + off), totalLen - off, &piece, &used,
        &finished);
    TEST_EXPECT_STATUS_OK(ctx, dst);
    if (piece.size > 0U) {
      memcpy(out + outLen, piece.data, piece.size);
      outLen += piece.size;
    }
    off += used;
  }
  TEST_EXPECT_TRUE(ctx, finished);
  TEST_EXPECT_EQ_U64(ctx, outLen, 11U);
  TEST_EXPECT_TRUE(ctx, memcmp(out, "hello world", 11U) == 0);
}

/* ========================================================================== */
/* HTTP Writer Round-Trip                                                     */
/* ========================================================================== */

static void CaseHttpWriterRoundTrip(MODULE_TYPE(Test, Context) *ctx,
                                    void *context) {
  (void)context;
  char buf[512];
  size_t pos = 0U;
  size_t w = 0U;

  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Protocol, HttpWriter, WriteResponseHead)(
               MODULE_CONST(Protocol, HttpVersion, HTTP_1_1), 200U,
               ViewStr(""), buf + pos, sizeof(buf) - pos, &w));
  pos += w;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Protocol, HttpWriter, WriteHeader)(
               ViewStr("Content-Length"), ViewStr("2"), buf + pos,
               sizeof(buf) - pos, &w));
  pos += w;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Protocol, HttpWriter, EndHeaders)(
               buf + pos, sizeof(buf) - pos, &w));
  pos += w;

  /* CRLF injection rejection */
  TEST_EXPECT_EQ_U64(
      ctx,
      MODULE_FUNC(Protocol, HttpWriter, WriteHeader)(
          ViewStr("X-Bad"), ViewStr("a\r\nInjected: 1"), buf + pos,
          sizeof(buf) - pos, &w),
      STATUS_CONST(INVALID_SEQUENCE));

  MODULE_TYPE(Protocol, HttpParser) parser;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Protocol, HttpParser, Create)(&parser, NULL));
  MODULE_TYPE(Protocol, HttpHeader) storage[8];
  MODULE_TYPE(Protocol, HttpHeaders) hdrs;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Protocol, HttpHeaders, InitStatic)(&hdrs, storage, 8U));
  MODULE_TYPE(Protocol, HttpResponseHead) resp;
  size_t consumed = 0U;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Protocol, HttpParser, ParseResponseHead)(
               &parser, buf, pos, &resp, &hdrs, &consumed));
  TEST_EXPECT_EQ_U64(ctx, resp.statusCode, 200U);
  TEST_EXPECT_EQ_U64(ctx, resp.contentLength, 2U);
  TEST_EXPECT_EQ_U64(ctx, consumed, pos);
}

/* ========================================================================== */
/* WebSocket Handshake (RFC 6455 Vector)                                      */
/* ========================================================================== */

static void CaseWsHandshake(MODULE_TYPE(Test, Context) *ctx, void *context) {
  (void)context;
  const char *rfcKey = "dGhlIHNhbXBsZSBub25jZQ==";
  const char *rfcAccept = "s3pPLMBiTxaQ9kYGzzhZRbK+xOo=";
  char accept[29];
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Protocol, WsHandshake, ComputeAccept)(ViewStr(rfcKey),
                                                             accept));
  TEST_EXPECT_TRUE(ctx, strcmp(accept, rfcAccept) == 0);

  /* Build & validate client request -> server response */
  char reqBuf[512];
  size_t reqLen = 0U;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Protocol, WsHandshake, BuildClientRequest)(
               ViewStr("example.com"), ViewStr("/chat"), ViewStr(rfcKey), NULL,
               reqBuf, sizeof(reqBuf), &reqLen));

  MODULE_TYPE(Protocol, HttpParser) parser;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Protocol, HttpParser, Create)(&parser, NULL));
  MODULE_TYPE(Protocol, HttpHeader) storage[16];
  MODULE_TYPE(Protocol, HttpHeaders) hdrs;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Protocol, HttpHeaders, InitStatic)(&hdrs, storage, 16U));
  MODULE_TYPE(Protocol, HttpRequestHead) reqHead;
  size_t consumed = 0U;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Protocol, HttpParser, ParseRequestHead)(
               &parser, reqBuf, reqLen, &reqHead, &hdrs, &consumed));
  MODULE_TYPE(Text, View8) clientKey;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Protocol, WsHandshake, ValidateClientRequest)(
               &reqHead, &hdrs, &clientKey));
  TEST_EXPECT_TRUE(ctx, clientKey.size == strlen(rfcKey) &&
                            memcmp(clientKey.data, rfcKey, clientKey.size) ==
                                0);

  char respBuf[512];
  size_t respLen = 0U;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Protocol, WsHandshake, BuildServerResponse)(
               clientKey, NULL, respBuf, sizeof(respBuf), &respLen));
  MODULE_TYPE(Protocol, HttpResponseHead) respHead;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Protocol, HttpParser, ParseResponseHead)(
               &parser, respBuf, respLen, &respHead, &hdrs, &consumed));
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Protocol, WsHandshake, ValidateServerResponse)(
               &respHead, &hdrs, ViewStr(rfcKey)));
}

/* ========================================================================== */
/* WebSocket Frame Parser & Writer                                            */
/* ========================================================================== */

static void CaseWsFrames(MODULE_TYPE(Test, Context) *ctx, void *context) {
  (void)context;
  MODULE_TYPE(Protocol, WsFrameParser) parser;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Protocol, WsFrameParser, Create)(&parser, true, 1024ULL));

  uint8_t wire[256];
  size_t written = 0U;
  MODULE_TYPE(Protocol, WsFrameHeader) hdr;
  memset(&hdr, 0, sizeof(hdr));
  hdr.fin = true;
  hdr.masked = true;
  hdr.opcode = MODULE_CONST(Protocol, WsOpcode, TEXT);
  hdr.maskKey[0] = 0x37U;
  hdr.maskKey[1] = 0xFAU;
  hdr.maskKey[2] = 0x21U;
  hdr.maskKey[3] = 0x3DU;
  hdr.payloadLength = 5U;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Protocol, WsFrameWriter, EncodeFrame)(
               &hdr, "Hello", wire, sizeof(wire), &written));
  TEST_EXPECT_EQ_U64(ctx, written, 11U);

  MODULE_TYPE(Protocol, WsFrameHeader) parsed;
  size_t consumed = 0U;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Protocol, WsFrameParser, ParseHeader)(
               &parser, wire, written, &parsed, &consumed));
  TEST_EXPECT_TRUE(ctx, parsed.fin);
  TEST_EXPECT_TRUE(ctx, parsed.masked);
  TEST_EXPECT_EQ_U64(ctx, parsed.opcode,
                     MODULE_CONST(Protocol, WsOpcode, TEXT));
  TEST_EXPECT_EQ_U64(ctx, parsed.payloadLength, 5U);
  MODULE_FUNC(Protocol, WsFrameWriter, ApplyMask)(
      wire + consumed, (size_t)parsed.payloadLength, parsed.maskKey, 0U);
  TEST_EXPECT_TRUE(ctx, memcmp(wire + consumed, "Hello", 5U) == 0);

  /* RSV bit set -> INVALID_SEQUENCE */
  uint8_t badRsv[6] = {0x91U, 0x80U, 0U, 0U, 0U, 0U};
  TEST_EXPECT_EQ_U64(
      ctx,
      MODULE_FUNC(Protocol, WsFrameParser, ParseHeader)(
          &parser, badRsv, sizeof(badRsv), &parsed, &consumed),
      STATUS_CONST(INVALID_SEQUENCE));

  /* Fragmented control frame -> INVALID_SEQUENCE */
  uint8_t badCtrl[6] = {0x09U, 0x80U, 0U, 0U, 0U, 0U};
  TEST_EXPECT_EQ_U64(
      ctx,
      MODULE_FUNC(Protocol, WsFrameParser, ParseHeader)(
          &parser, badCtrl, sizeof(badCtrl), &parsed, &consumed),
      STATUS_CONST(INVALID_SEQUENCE));

  /* Non-canonical 16-bit length (125 encoded with tag 126) -> INVALID_SEQUENCE */
  uint8_t nonCanon[8] = {0x81U, 0xFEU, 0x00U, 125U, 0U, 0U, 0U, 0U};
  TEST_EXPECT_EQ_U64(
      ctx,
      MODULE_FUNC(Protocol, WsFrameParser, ParseHeader)(
          &parser, nonCanon, sizeof(nonCanon), &parsed, &consumed),
      STATUS_CONST(INVALID_SEQUENCE));

  /* Unmasked frame when requireMasked=true -> INVALID_SEQUENCE */
  uint8_t unmasked[2] = {0x81U, 0x00U};
  TEST_EXPECT_EQ_U64(
      ctx,
      MODULE_FUNC(Protocol, WsFrameParser, ParseHeader)(
          &parser, unmasked, sizeof(unmasked), &parsed, &consumed),
      STATUS_CONST(INVALID_SEQUENCE));
}

/* ========================================================================== */
/* In-Memory Loopback: HTTP & WebSocket (Portable / WASI-Safe)                */
/* ========================================================================== */

static OPSTATUS TestHttpHandler(
    const MODULE_TYPE(Protocol, HttpRequestHead) *request,
    const MODULE_TYPE(Protocol, HttpHeaders) *headers,
    MODULE_TYPE(Text, View8) body,
    MODULE_TYPE(Protocol, HttpResponseWriter) *response, void *context) {
  (void)request;
  (void)headers;
  (void)context;
  return MODULE_FUNC(Protocol, HttpResponseWriter, SendSimple)(
      response, 200U, ViewStr("text/plain"), body.data, body.size);
}

static void CaseInMemoryLoopback(MODULE_TYPE(Test, Context) *ctx,
                                 void *context) {
  (void)context;
  uint8_t reqBuf[1024];
  uint8_t respBuf[1024];
  MODULE_TYPE(Memory, Stream) reqWrite;
  MODULE_TYPE(Memory, Stream) reqRead;
  MODULE_TYPE(Memory, Stream) respWrite;
  MODULE_TYPE(Memory, Stream) respRead;

  TEST_EXPECT_STATUS_OK(ctx, MODULE_FUNC(Memory, Stream, InitWrite)(
                                 &reqWrite, reqBuf, sizeof(reqBuf)));
  TEST_EXPECT_STATUS_OK(ctx, MODULE_FUNC(Memory, Stream, InitRead)(
                                 &reqRead, reqBuf, sizeof(reqBuf)));
  TEST_EXPECT_STATUS_OK(ctx, MODULE_FUNC(Memory, Stream, InitWrite)(
                                 &respWrite, respBuf, sizeof(respBuf)));
  TEST_EXPECT_STATUS_OK(ctx, MODULE_FUNC(Memory, Stream, InitRead)(
                                 &respRead, respBuf, sizeof(respBuf)));

  /* Pre-populate HTTP request via writer */
  MODULE_TYPE(Protocol, Transport) serverT =
      MODULE_FUNC(Protocol, Transport, FromStream)(&reqRead, &respWrite);
  const char *rawHttp =
      "POST /echo HTTP/1.1\r\n"
      "Host: mem\r\n"
      "Content-Length: 9\r\n"
      "\r\n"
      "cosmeron!";
  size_t rawHttpLen = strlen(rawHttp);
  TEST_EXPECT_STATUS_OK(ctx, MODULE_FUNC(Memory, Stream, WriteBytes)(
                                 &reqWrite, rawHttp, rawHttpLen));
  TEST_EXPECT_STATUS_OK(ctx, MODULE_FUNC(Memory, Stream, InitRead)(
                                 &reqRead, reqBuf, rawHttpLen));

  MODULE_TYPE(Protocol, HttpServer) server;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Protocol, HttpServer, Create)(&server, NULL));
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Protocol, HttpServer, ServeConnection)(
               &server, &serverT,
               DELEGATE_FUNC(ProtocolHttpHandlerFn_Bind)(TestHttpHandler,
                                                         NULL)));
  size_t respSize = MODULE_FUNC(Memory, Stream, Position)(&respWrite);
  TEST_EXPECT_STATUS_OK(ctx, MODULE_FUNC(Memory, Stream, InitRead)(
                                 &respRead, respBuf, respSize));

  MODULE_TYPE(Protocol, Transport) clientT =
      MODULE_FUNC(Protocol, Transport, FromStream)(&respRead, &reqWrite);
  TEST_EXPECT_STATUS_OK(ctx, MODULE_FUNC(Memory, Stream, InitWrite)(
                                 &reqWrite, reqBuf, sizeof(reqBuf)));

  MODULE_TYPE(Protocol, HttpClient) client;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Protocol, HttpClient, Create)(&client, NULL));
  MODULE_TYPE(Protocol, HttpRequestHead) reqHead;
  memset(&reqHead, 0, sizeof(reqHead));
  reqHead.method = MODULE_CONST(Protocol, HttpMethod, POST);
  reqHead.target = ViewStr("/echo");
  reqHead.version = MODULE_CONST(Protocol, HttpVersion, HTTP_1_1);
  MODULE_TYPE(Protocol, HttpResponse) resp;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Protocol, HttpClient, Send)(
               &client, &clientT, &reqHead, NULL, "cosmeron!", 9U, &resp));
  TEST_EXPECT_EQ_U64(ctx, resp.head.statusCode, 200U);
  TEST_EXPECT_EQ_U64(ctx, resp.bodySize, 9U);
  TEST_EXPECT_TRUE(ctx, memcmp(resp.body, "cosmeron!", 9U) == 0);
  MODULE_FUNC(Protocol, HttpClient, FreeResponse)(&client, &resp);
  MODULE_FUNC(Protocol, HttpClient, Destroy)(&client);
  MODULE_FUNC(Protocol, HttpServer, Destroy)(&server);

  /* WebSocket fragmented message + close loopback over Memory_Stream */
  uint8_t wsBuf[1024];
  MODULE_TYPE(Memory, Stream) wsWrite;
  MODULE_TYPE(Memory, Stream) wsRead;
  TEST_EXPECT_STATUS_OK(ctx, MODULE_FUNC(Memory, Stream, InitWrite)(
                                 &wsWrite, wsBuf, sizeof(wsBuf)));

  MODULE_TYPE(Random, XoshiroState) xstate;
  MODULE_TYPE(Random, Source) rng;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Random, Source, InitWithState)(
               &rng, MODULE_FUNC(Random, Xoshiro, Descriptor)(), &xstate,
               sizeof(xstate), UINT64_C(0x123456789ABCDEF0), NULL));

  MODULE_TYPE(Protocol, Transport) wsClientT =
      MODULE_FUNC(Protocol, Transport, FromStream)(NULL, &wsWrite);
  MODULE_TYPE(Protocol, WsConnection) wsClient;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Protocol, WsConnection, InitClient)(&wsClient, wsClientT,
                                                           &rng, NULL));
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Protocol, WsConnection, SendFrame)(
               &wsClient, MODULE_CONST(Protocol, WsOpcode, TEXT), false,
               "Hel", 3U));
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Protocol, WsConnection, SendFrame)(
               &wsClient, MODULE_CONST(Protocol, WsOpcode, CONTINUATION), true,
               "lo!", 3U));
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Protocol, WsConnection, SendClose)(
               &wsClient,
               (uint16_t)MODULE_CONST(Protocol, WsCloseCode, NORMAL),
               ViewStr("bye")));

  size_t wsWritten = MODULE_FUNC(Memory, Stream, Position)(&wsWrite);
  TEST_EXPECT_STATUS_OK(ctx, MODULE_FUNC(Memory, Stream, InitRead)(
                                 &wsRead, wsBuf, wsWritten));
  MODULE_TYPE(Protocol, Transport) wsServerT =
      MODULE_FUNC(Protocol, Transport, FromStream)(&wsRead, NULL);
  MODULE_TYPE(Protocol, WsConnection) wsServer;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Protocol, WsConnection, InitServer)(&wsServer, wsServerT,
                                                           NULL));

  MODULE_TYPE(Protocol, WsMessage) msg;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Protocol, WsConnection, RecvMessage)(&wsServer, &msg));
  TEST_EXPECT_EQ_U64(ctx, msg.opcode, MODULE_CONST(Protocol, WsOpcode, TEXT));
  TEST_EXPECT_EQ_U64(ctx, msg.size, 6U);
  TEST_EXPECT_TRUE(ctx, memcmp(msg.data, "Hello!", 6U) == 0);
  MODULE_FUNC(Protocol, WsConnection, FreeMessage)(&wsServer, &msg);

  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Protocol, WsConnection, RecvMessage)(&wsServer, &msg));
  TEST_EXPECT_EQ_U64(ctx, msg.opcode, MODULE_CONST(Protocol, WsOpcode, CLOSE));
  TEST_EXPECT_EQ_U64(ctx, msg.closeCode,
                     MODULE_CONST(Protocol, WsCloseCode, NORMAL));
  TEST_EXPECT_EQ_U64(ctx, msg.size, 3U);
  TEST_EXPECT_TRUE(ctx, memcmp(msg.data, "bye", 3U) == 0);
  MODULE_FUNC(Protocol, WsConnection, FreeMessage)(&wsServer, &msg);
}

/* ========================================================================== */
/* TCP + HttpReactor Integration Test                                         */
/* ========================================================================== */

#if OS_POSIX || OS_WINDOWS
typedef struct {
  MODULE_TYPE(Protocol, HttpServer) *server;
  MODULE_TYPE(Reactor, Loop) *loop;
  uint16_t port;
  bool served;
} ProtocolReactorTestState;

static void ProtocolReactorThread(void *arg) {
  ProtocolReactorTestState *st = (ProtocolReactorTestState *)arg;
  size_t processed = 0U;
  MODULE_TYPE(Chrono, Span) timeout = {2000000000};
  (void)MODULE_FUNC(Reactor, Loop, RunWithTimeout)(st->loop, timeout,
                                                   &processed);
  st->served = processed > 0U;
}

static void CaseHttpReactorIntegration(MODULE_TYPE(Test, Context) *ctx,
                                       void *context) {
  (void)context;
  MODULE_TYPE(Protocol, HttpServer) server;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Protocol, HttpServer, Create)(&server, NULL));
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Protocol, HttpServer, Listen)(&server, 0U));
  MODULE_TYPE(Network, Endpoint) ep;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Network, Listener, LocalEndpoint)(
               MODULE_FUNC(Protocol, HttpServer, Listener)(&server), &ep));

  MODULE_TYPE(Reactor, Loop) loop;
  TEST_EXPECT_STATUS_OK(ctx, MODULE_FUNC(Reactor, Loop, Create)(&loop));
  MODULE_TYPE(Protocol, HttpReactorBinding) binding;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Protocol, HttpReactor, AttachServer)(
               &loop, &server,
               DELEGATE_FUNC(ProtocolHttpHandlerFn_Bind)(TestHttpHandler, NULL),
               &binding));

  ProtocolReactorTestState st = {&server, &loop, ep.port, false};
  MODULE_TYPE(Concurrency, Thread) thr;
  TEST_EXPECT_STATUS_OK(
      ctx,
      MODULE_FUNC(Concurrency, Thread, Create)(
          &thr, DELEGATE_FUNC(ConcurrencyThreadEntry_Bind)(
                    ProtocolReactorThread, &st)));

  char urlBuf[64];
  int urlLen =
      snprintf(urlBuf, sizeof(urlBuf), "http://127.0.0.1:%u/ping", ep.port);
  TEST_EXPECT_TRUE(ctx, urlLen > 0);

  MODULE_TYPE(Protocol, HttpClient) client;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Protocol, HttpClient, Create)(&client, NULL));
  MODULE_TYPE(Protocol, HttpResponse) resp;
  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Protocol, HttpClient, RequestUrl)(
               &client, MODULE_CONST(Protocol, HttpMethod, POST),
               ViewStr(urlBuf), NULL, "pong", 4U, &resp));
  TEST_EXPECT_EQ_U64(ctx, resp.head.statusCode, 200U);
  TEST_EXPECT_EQ_U64(ctx, resp.bodySize, 4U);
  TEST_EXPECT_TRUE(ctx, memcmp(resp.body, "pong", 4U) == 0);
  MODULE_FUNC(Protocol, HttpClient, FreeResponse)(&client, &resp);
  MODULE_FUNC(Protocol, HttpClient, Destroy)(&client);

  TEST_EXPECT_STATUS_OK(ctx, MODULE_FUNC(Concurrency, Thread, Join)(&thr));
  TEST_EXPECT_TRUE(ctx, st.served);

  TEST_EXPECT_STATUS_OK(
      ctx, MODULE_FUNC(Protocol, HttpReactor, DetachServer)(&loop, &binding));
  MODULE_FUNC(Reactor, Loop, Destroy)(&loop);
  MODULE_FUNC(Protocol, HttpServer, Destroy)(&server);
}
#endif

/* ========================================================================== */
/* Entry Point                                                                */
/* ========================================================================== */

int main(void) {
  MODULE_TYPE(Test, Suite) suite;
  memset(&suite, 0, sizeof(suite));
  if (MODULE_FUNC(Test, Suite, Create)(&suite, "Protocol") !=
      STATUS_CONST(SUCCESS)) {
    return 1;
  }

  (void)MODULE_FUNC(Test, Suite, AddCase)(
      &suite, "SHA1Vectors",
      DELEGATE_FUNC(TestCaseFn_Bind)(CaseSHA1Vectors, NULL));
  (void)MODULE_FUNC(Test, Suite, AddCase)(
      &suite, "HttpMessageAndHeaders",
      DELEGATE_FUNC(TestCaseFn_Bind)(CaseHttpMessageAndHeaders, NULL));
  (void)MODULE_FUNC(Test, Suite, AddCase)(
      &suite, "HttpParserAndSecurity",
      DELEGATE_FUNC(TestCaseFn_Bind)(CaseHttpParserAndSecurity, NULL));
  (void)MODULE_FUNC(Test, Suite, AddCase)(
      &suite, "HttpWriterRoundTrip",
      DELEGATE_FUNC(TestCaseFn_Bind)(CaseHttpWriterRoundTrip, NULL));
  (void)MODULE_FUNC(Test, Suite, AddCase)(
      &suite, "WsHandshake",
      DELEGATE_FUNC(TestCaseFn_Bind)(CaseWsHandshake, NULL));
  (void)MODULE_FUNC(Test, Suite, AddCase)(
      &suite, "WsFrames", DELEGATE_FUNC(TestCaseFn_Bind)(CaseWsFrames, NULL));
  (void)MODULE_FUNC(Test, Suite, AddCase)(
      &suite, "InMemoryLoopback",
      DELEGATE_FUNC(TestCaseFn_Bind)(CaseInMemoryLoopback, NULL));
#if OS_POSIX || OS_WINDOWS
  (void)MODULE_FUNC(Test, Suite, AddCase)(
      &suite, "HttpReactorIntegration",
      DELEGATE_FUNC(TestCaseFn_Bind)(CaseHttpReactorIntegration, NULL));
#endif

  MODULE_TYPE(Test, Runner) runner;
  memset(&runner, 0, sizeof(runner));
  if (MODULE_FUNC(Test, Runner, Create)(&runner) != STATUS_CONST(SUCCESS)) {
    MODULE_FUNC(Test, Suite, Destroy)(&suite);
    return 1;
  }
  (void)MODULE_FUNC(Test, Runner, AddSuite)(&runner, &suite);

  MODULE_TYPE(Test, RunnerOptions) opts;
  memset(&opts, 0, sizeof(opts));
  opts.format = MODULE_CONST(Test, OutputFormat, PRETTY);

  MODULE_TYPE(Test, RunSummary) summary;
  memset(&summary, 0, sizeof(summary));
  OPSTATUS st = MODULE_FUNC(Test, Runner, Run)(&runner, &opts, &summary);
  MODULE_FUNC(Test, Runner, Destroy)(&runner);
  MODULE_FUNC(Test, Suite, Destroy)(&suite);
  return (st == STATUS_CONST(SUCCESS) && summary.failed == 0U) ? 0 : 1;
}
