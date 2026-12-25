#pragma once

#include "../../../Core/Condition/Status.h"
#include "../../../Core/Memory/Alloc.h"
#include "../../../Core/Memory/Operations.h"
#include "../../../Core/Module/Module.h"
#include "../../../Core/Preprocessor/Detect/Detect.h"
#include "../../Text/View/View.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* ========================================================================== */
/* Per-Module & Per-Target FunctionTable Disable Adapters                     */
/* ========================================================================== */

#if defined(PROTOCOL_DISABLE_FUNCTION_TABLE) &&                                \
    !defined(COSMERON_DISABLE_FT_Protocol)
#define COSMERON_DISABLE_FT_Protocol 1
#endif
#if defined(PROTOCOL_TRANSPORT_DISABLE_FUNCTION_TABLE) &&                      \
    !defined(COSMERON_DISABLE_FT_Protocol_Transport)
#define COSMERON_DISABLE_FT_Protocol_Transport 1
#endif
#if defined(PROTOCOL_HTTP_HEADERS_DISABLE_FUNCTION_TABLE) &&                   \
    !defined(COSMERON_DISABLE_FT_Protocol_HttpHeaders)
#define COSMERON_DISABLE_FT_Protocol_HttpHeaders 1
#endif
#if defined(PROTOCOL_HTTP_MESSAGE_DISABLE_FUNCTION_TABLE) &&                   \
    !defined(COSMERON_DISABLE_FT_Protocol_HttpMessage)
#define COSMERON_DISABLE_FT_Protocol_HttpMessage 1
#endif
#if defined(PROTOCOL_HTTP_PARSER_DISABLE_FUNCTION_TABLE) &&                    \
    !defined(COSMERON_DISABLE_FT_Protocol_HttpParser)
#define COSMERON_DISABLE_FT_Protocol_HttpParser 1
#endif
#if defined(PROTOCOL_HTTP_CHUNK_DECODER_DISABLE_FUNCTION_TABLE) &&             \
    !defined(COSMERON_DISABLE_FT_Protocol_HttpChunkDecoder)
#define COSMERON_DISABLE_FT_Protocol_HttpChunkDecoder 1
#endif
#if defined(PROTOCOL_HTTP_WRITER_DISABLE_FUNCTION_TABLE) &&                    \
    !defined(COSMERON_DISABLE_FT_Protocol_HttpWriter)
#define COSMERON_DISABLE_FT_Protocol_HttpWriter 1
#endif
#if defined(PROTOCOL_HTTP_CLIENT_DISABLE_FUNCTION_TABLE) &&                    \
    !defined(COSMERON_DISABLE_FT_Protocol_HttpClient)
#define COSMERON_DISABLE_FT_Protocol_HttpClient 1
#endif
#if defined(PROTOCOL_HTTP_RESPONSE_WRITER_DISABLE_FUNCTION_TABLE) &&           \
    !defined(COSMERON_DISABLE_FT_Protocol_HttpResponseWriter)
#define COSMERON_DISABLE_FT_Protocol_HttpResponseWriter 1
#endif
#if defined(PROTOCOL_HTTP_SERVER_DISABLE_FUNCTION_TABLE) &&                    \
    !defined(COSMERON_DISABLE_FT_Protocol_HttpServer)
#define COSMERON_DISABLE_FT_Protocol_HttpServer 1
#endif
#if defined(PROTOCOL_HTTP_REACTOR_DISABLE_FUNCTION_TABLE) &&                   \
    !defined(COSMERON_DISABLE_FT_Protocol_HttpReactor)
#define COSMERON_DISABLE_FT_Protocol_HttpReactor 1
#endif
#if defined(PROTOCOL_WS_HANDSHAKE_DISABLE_FUNCTION_TABLE) &&                   \
    !defined(COSMERON_DISABLE_FT_Protocol_WsHandshake)
#define COSMERON_DISABLE_FT_Protocol_WsHandshake 1
#endif
#if defined(PROTOCOL_WS_FRAME_PARSER_DISABLE_FUNCTION_TABLE) &&                \
    !defined(COSMERON_DISABLE_FT_Protocol_WsFrameParser)
#define COSMERON_DISABLE_FT_Protocol_WsFrameParser 1
#endif
#if defined(PROTOCOL_WS_FRAME_WRITER_DISABLE_FUNCTION_TABLE) &&                \
    !defined(COSMERON_DISABLE_FT_Protocol_WsFrameWriter)
#define COSMERON_DISABLE_FT_Protocol_WsFrameWriter 1
#endif
#if defined(PROTOCOL_WS_CONNECTION_DISABLE_FUNCTION_TABLE) &&                  \
    !defined(COSMERON_DISABLE_FT_Protocol_WsConnection)
#define COSMERON_DISABLE_FT_Protocol_WsConnection 1
#endif

/* ========================================================================== */
/* Internal Constants Table (Row-Tuple Pattern)                               */
/* ========================================================================== */

#define PROTOCOL_INTERNAL_CONST_COL_NAME(NAME, VALUE) NAME
#define PROTOCOL_INTERNAL_CONST_COL_VALUE(NAME, VALUE) VALUE
#define PROTOCOL_INTERNAL_CONST_GET(FIELD, ROW)                                \
  PP_OP_CAT2(PROTOCOL_INTERNAL_CONST_COL_, FIELD) ROW

#define PROTOCOL_INTERNAL_CONST_TABLE(X)                                       \
  X((DEFAULT_MAX_START_LINE_BYTES, 8192))                                      \
  X((DEFAULT_MAX_HEADER_BYTES, 16384))                                         \
  X((DEFAULT_MAX_HEADER_COUNT, 128))                                           \
  X((DEFAULT_MAX_CHUNK_BYTES, 16777216))                                       \
  X((DEFAULT_MAX_BODY_BYTES, 16777216))                                        \
  X((DEFAULT_MAX_WS_MESSAGE_BYTES, 16777216))                                  \
  X((DEFAULT_HEADER_CAPACITY, 16))                                             \
  X((IO_SCRATCH_BYTES, 4096))                                                  \
  X((HTTP_DEFAULT_PORT, 80))                                                   \
  X((WS_CONTROL_MAX_BYTES, 125))                                               \
  X((WS_LEN16_TAG, 126))                                                       \
  X((WS_LEN64_TAG, 127))                                                       \
  X((WS_KEY_RAW_BYTES, 16))                                                    \
  X((WS_KEY_B64_LENGTH, 24))                                                   \
  X((WS_ACCEPT_B64_LENGTH, 28))                                                \
  X((WS_MASK_BYTES, 4))                                                        \
  X((WS_BASE_HEADER_BYTES, 2))                                                 \
  X((WS_EXT16_HEADER_BYTES, 4))                                                \
  X((WS_EXT64_HEADER_BYTES, 10))                                               \
  X((WS_MAX_HEADER_BYTES, 14))                                                 \
  X((WS_GUID_LENGTH, 36))                                                      \
  X((WS_CLOSE_CODE_BYTES, 2))                                                  \
  X((WS_FIN_BIT, 0x80))                                                        \
  X((WS_RSV_MASK, 0x70))                                                       \
  X((WS_OPCODE_MASK, 0x0F))                                                    \
  X((WS_MASK_BIT, 0x80))                                                       \
  X((WS_LEN_MASK, 0x7F))

/* ========================================================================== */
/* Shared Internal Helpers                                                    */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Protocol,
    INTERNAL(
        ENUM(Const, PROTOCOL_INTERNAL_CONST_TABLE),

        FUNCTION_INLINE(char, AsciiToLower, (char c), {
          if (c >= 'A' && c <= 'Z') {
            return (char)(c + ('a' - 'A'));
          }
          return c;
        }),

        FUNCTION_INLINE(bool, EqualsIgnoreCase,
                        (const char *a, const char *b, size_t len), {
          for (size_t i = 0U; i < len; ++i) {
            if (MODULE_IFUNC(Protocol, AsciiToLower)(a[i]) !=
                MODULE_IFUNC(Protocol, AsciiToLower)(b[i])) {
              return false;
            }
          }
          return true;
        }),

        FUNCTION_INLINE(bool, ViewEqualsIgnoreCase,
                        (MODULE_TYPE(Text, View8) a,
                         MODULE_TYPE(Text, View8) b), {
          if (a.size != b.size) {
            return false;
          }
          if (a.size == 0U) {
            return true;
          }
          if (a.data == NULL || b.data == NULL) {
            return false;
          }
          return MODULE_IFUNC(Protocol, EqualsIgnoreCase)(a.data, b.data,
                                                          a.size);
        }),

        FUNCTION_INLINE(MODULE_TYPE(Text, View8), ViewFromCStr,
                        (const char *s), {
          MODULE_TYPE(Text, View8) v = {NULL, 0U};
          if (s != NULL) {
            v.data = s;
            v.size = strlen(s);
          }
          return v;
        }),

        FUNCTION_INLINE(bool, IsHttpTChar, (char c), {
          if ((c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') ||
              (c >= 'a' && c <= 'z')) {
            return true;
          }
          switch (c) {
          case '!':
          case '#':
          case '$':
          case '%':
          case '&':
          case '\'':
          case '*':
          case '+':
          case '-':
          case '.':
          case '^':
          case '_':
          case '`':
          case '|':
          case '~':
            return true;
          default:
            return false;
          }
        }),

        FUNCTION_INLINE(bool, IsHttpOws, (char c), {
          return c == ' ' || c == '\t';
        }),

        FUNCTION_INLINE(MODULE_TYPE(Text, View8), TrimOws,
                        (MODULE_TYPE(Text, View8) view), {
          while (view.size > 0U &&
                 MODULE_IFUNC(Protocol, IsHttpOws)(view.data[0])) {
            view.data++;
            view.size--;
          }
          while (view.size > 0U &&
                 MODULE_IFUNC(Protocol, IsHttpOws)(view.data[view.size - 1U])) {
            view.size--;
          }
          return view;
        }),

        FUNCTION_INLINE(bool, ContainsCrlf, (const char *data, size_t len), {
          for (size_t i = 0U; i < len; ++i) {
            if (data[i] == '\r' || data[i] == '\n') {
              return true;
            }
          }
          return false;
        }),

        FUNCTION_INLINE(bool, FindCRLF,
                        (const char *data, size_t size, size_t *outPos), {
          for (size_t i = 0U; i + 1U < size; ++i) {
            if (data[i] == '\r' && data[i + 1U] == '\n') {
              *outPos = i;
              return true;
            }
          }
          return false;
        }),

        FUNCTION_INLINE(OPSTATUS, ParseDecU64,
                        (MODULE_TYPE(Text, View8) view, uint64_t *outValue), {
          if (view.size == 0U || view.data == NULL || outValue == NULL) {
            return STATUS_CONST(INVALID_SEQUENCE);
          }
          uint64_t val = 0ULL;
          for (size_t i = 0U; i < view.size; ++i) {
            char c = view.data[i];
            if (c < '0' || c > '9') {
              return STATUS_CONST(INVALID_SEQUENCE);
            }
            uint64_t digit = (uint64_t)(c - '0');
            if (val > (UINT64_MAX - digit) / 10ULL) {
              return STATUS_CONST(ARITHMETIC_OVERFLOW);
            }
            val = val * 10ULL + digit;
          }
          *outValue = val;
          return STATUS_CONST(SUCCESS);
        }),

        FUNCTION_INLINE(OPSTATUS, ParseHexU64,
                        (MODULE_TYPE(Text, View8) view, uint64_t *outValue), {
          if (view.size == 0U || view.data == NULL || outValue == NULL) {
            return STATUS_CONST(INVALID_SEQUENCE);
          }
          uint64_t val = 0ULL;
          for (size_t i = 0U; i < view.size; ++i) {
            char c = view.data[i];
            uint64_t digit;
            if (c >= '0' && c <= '9') {
              digit = (uint64_t)(c - '0');
            } else if (c >= 'a' && c <= 'f') {
              digit = (uint64_t)(c - 'a' + 10);
            } else if (c >= 'A' && c <= 'F') {
              digit = (uint64_t)(c - 'A' + 10);
            } else {
              return STATUS_CONST(INVALID_SEQUENCE);
            }
            if (val > (UINT64_MAX >> 4U)) {
              return STATUS_CONST(ARITHMETIC_OVERFLOW);
            }
            val = (val << 4U) | digit;
          }
          *outValue = val;
          return STATUS_CONST(SUCCESS);
        }),

        FUNCTION_INLINE(bool, HeaderValueHasToken,
                        (MODULE_TYPE(Text, View8) headerValue,
                         MODULE_TYPE(Text, View8) token), {
          if (token.size == 0U || headerValue.size == 0U) {
            return false;
          }
          size_t pos = 0U;
          while (pos < headerValue.size) {
            size_t start = pos;
            while (pos < headerValue.size && headerValue.data[pos] != ',') {
              pos++;
            }
            MODULE_TYPE(Text, View8) part = {headerValue.data + start,
                                             pos - start};
            part = MODULE_IFUNC(Protocol, TrimOws)(part);
            if (MODULE_IFUNC(Protocol, ViewEqualsIgnoreCase)(part, token)) {
              return true;
            }
            if (pos < headerValue.size) {
              pos++;
            }
          }
          return false;
        }),

        FUNCTION_INLINE(OPSTATUS, FormatU64Dec,
                        (uint64_t value, char *dst, size_t cap,
                         size_t *outLen), {
          char rev[24];
          size_t n = 0U;
          if (value == 0ULL) {
            rev[n++] = '0';
          } else {
            while (value > 0ULL) {
              rev[n++] = (char)('0' + (value % 10ULL));
              value /= 10ULL;
            }
          }
          if (n > cap) {
            return STATUS_CONST(INSUFFICIENT_SPACE);
          }
          for (size_t i = 0U; i < n; ++i) {
            dst[i] = rev[n - 1U - i];
          }
          *outLen = n;
          return STATUS_CONST(SUCCESS);
        }),

        FUNCTION_INLINE(OPSTATUS, FormatU64Hex,
                        (uint64_t value, char *dst, size_t cap,
                         size_t *outLen), {
          static const char hex[] = "0123456789abcdef";
          char rev[20];
          size_t n = 0U;
          if (value == 0ULL) {
            rev[n++] = '0';
          } else {
            while (value > 0ULL) {
              rev[n++] = hex[value & 0x0FULL];
              value >>= 4U;
            }
          }
          if (n > cap) {
            return STATUS_CONST(INSUFFICIENT_SPACE);
          }
          for (size_t i = 0U; i < n; ++i) {
            dst[i] = rev[n - 1U - i];
          }
          *outLen = n;
          return STATUS_CONST(SUCCESS);
        }),

        FUNCTION_INLINE(uint16_t, LoadBE16, (const uint8_t in[2]), {
          return (uint16_t)(((uint16_t)in[0] << 8U) | (uint16_t)in[1]);
        }),

        FUNCTION_INLINE(uint64_t, LoadBE64, (const uint8_t in[8]), {
          return ((uint64_t)in[0] << 56U) | ((uint64_t)in[1] << 48U) |
                 ((uint64_t)in[2] << 40U) | ((uint64_t)in[3] << 32U) |
                 ((uint64_t)in[4] << 24U) | ((uint64_t)in[5] << 16U) |
                 ((uint64_t)in[6] << 8U) | (uint64_t)in[7];
        }),

        PROCEDURE_INLINE(StoreBE16, (uint8_t out[2], uint16_t value), {
          out[0] = (uint8_t)((value >> 8U) & 0xFFU);
          out[1] = (uint8_t)(value & 0xFFU);
        }),

        PROCEDURE_INLINE(StoreBE64, (uint8_t out[8], uint64_t value), {
          out[0] = (uint8_t)((value >> 56U) & 0xFFU);
          out[1] = (uint8_t)((value >> 48U) & 0xFFU);
          out[2] = (uint8_t)((value >> 40U) & 0xFFU);
          out[3] = (uint8_t)((value >> 32U) & 0xFFU);
          out[4] = (uint8_t)((value >> 24U) & 0xFFU);
          out[5] = (uint8_t)((value >> 16U) & 0xFFU);
          out[6] = (uint8_t)((value >> 8U) & 0xFFU);
          out[7] = (uint8_t)(value & 0xFFU);
        }),

        FUNCTION_INLINE(OPSTATUS, AllocBytes, (void **outPtr, size_t size), {
          *outPtr = NULL;
          return MODULE_FUNC(Memory, Alloc, Bytes)(outPtr, size);
        }),

        PROCEDURE_INLINE(FreeBytes, (void *ptr), {
          if (ptr != NULL) {
            void *p = ptr;
            (void)MODULE_FUNC(Memory, Alloc, Free)(&p);
          }
        }),

        FUNCTION_INLINE(OPSTATUS, AppendBuffer,
                        (uint8_t **buf, size_t *size, size_t *cap,
                         const uint8_t *data, size_t len, size_t maxBytes), {
          if (len == 0U) {
            return STATUS_CONST(SUCCESS);
          }
          if (*size > maxBytes || len > maxBytes - *size) {
            return STATUS_CONST(OUT_OF_RANGE);
          }
          size_t needed = *size + len;
          if (needed > *cap) {
            size_t newCap = *cap == 0U ? 256U : *cap;
            while (newCap < needed) {
              if (newCap > maxBytes / 2U) {
                newCap = needed;
                break;
              }
              newCap *= 2U;
            }
            void *mem = NULL;
            if (MODULE_IFUNC(Protocol, AllocBytes)(&mem, newCap) !=
                    STATUS_CONST(SUCCESS) ||
                mem == NULL) {
              return STATUS_CONST(OUT_OF_MEMORY);
            }
            if (*buf != NULL && *size > 0U) {
              memcpy(mem, *buf, *size);
            }
            MODULE_IFUNC(Protocol, FreeBytes)(*buf);
            *buf = (uint8_t *)mem;
            *cap = newCap;
          }
          memcpy(*buf + *size, data, len);
          *size = needed;
          return STATUS_CONST(SUCCESS);
        })
    )
));

/* EOF */
