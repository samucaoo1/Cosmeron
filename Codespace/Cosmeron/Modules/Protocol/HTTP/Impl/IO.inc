#pragma once

/* ========================================================================== */
/* Shared HTTP Body Readers (Client & Server)                                 */
/* ========================================================================== */

COSMERON_PROTECTED(MODULE(DOMAIN(Modules), Protocol,
    INTERNAL_EX(HttpIO,
        FUNCTION_INLINE(OPSTATUS, ReadChunkedBody,
                        (const MODULE_TYPE(Protocol, Transport) *transport,
                         uint64_t maxChunkSize, size_t maxBodyBytes,
                         const uint8_t *tail, size_t tailLen,
                         uint8_t **outBody, size_t *outBodySize,
                         size_t *outBodyCap), {
          char scratch[MODULE_CONST(Protocol, Internal, IO_SCRATCH_BYTES)];
          MODULE_TYPE(Protocol, HttpChunkDecoder) dec;
          (void)MODULE_FUNC(Protocol, HttpChunkDecoder, Create)(&dec,
                                                                maxChunkSize);
          uint8_t *inBuf = NULL;
          size_t inLen = 0U;
          size_t inCap = 0U;
          size_t inOff = 0U;
          OPSTATUS st = STATUS_CONST(SUCCESS);

          if (tailLen > 0U) {
            st = MODULE_IFUNC(Protocol, AppendBuffer)(
                &inBuf, &inLen, &inCap, tail, tailLen, maxBodyBytes + 4096U);
            if (st != STATUS_CONST(SUCCESS)) {
              return st;
            }
          }

          bool done = false;
          while (!done) {
            MODULE_TYPE(Text, View8) chunk = {NULL, 0U};
            size_t used = 0U;
            st = MODULE_FUNC(Protocol, HttpChunkDecoder, Decode)(
                &dec, inBuf + inOff, inLen - inOff, &chunk, &used, &done);
            inOff += used;
            if (chunk.size > 0U) {
              OPSTATUS ast = MODULE_IFUNC(Protocol, AppendBuffer)(
                  outBody, outBodySize, outBodyCap, (const uint8_t *)chunk.data,
                  chunk.size, maxBodyBytes);
              if (ast != STATUS_CONST(SUCCESS)) {
                MODULE_IFUNC(Protocol, FreeBytes)(inBuf);
                return ast;
              }
            }
            if (st == STATUS_CONST(SUCCESS)) {
              continue;
            }
            if (st != STATUS_CONST(INCOMPLETE_SEQUENCE)) {
              MODULE_IFUNC(Protocol, FreeBytes)(inBuf);
              return st;
            }
            if (inOff > 0U && inOff < inLen) {
              memmove(inBuf, inBuf + inOff, inLen - inOff);
              inLen -= inOff;
              inOff = 0U;
            } else if (inOff == inLen) {
              inLen = 0U;
              inOff = 0U;
            }
            size_t got = 0U;
            st = MODULE_FUNC(Protocol, Transport, Read)(
                transport, scratch, sizeof(scratch), &got);
            if (st != STATUS_CONST(SUCCESS) || got == 0U) {
              MODULE_IFUNC(Protocol, FreeBytes)(inBuf);
              return st != STATUS_CONST(SUCCESS)
                         ? st
                         : STATUS_CONST(INCOMPLETE_SEQUENCE);
            }
            st = MODULE_IFUNC(Protocol, AppendBuffer)(
                &inBuf, &inLen, &inCap, (const uint8_t *)scratch, got,
                maxBodyBytes + 4096U);
            if (st != STATUS_CONST(SUCCESS)) {
              MODULE_IFUNC(Protocol, FreeBytes)(inBuf);
              return st;
            }
          }
          MODULE_IFUNC(Protocol, FreeBytes)(inBuf);
          return STATUS_CONST(SUCCESS);
        }),

        FUNCTION_INLINE(OPSTATUS, ReadFixedBody,
                        (const MODULE_TYPE(Protocol, Transport) *transport,
                         uint64_t expected, size_t maxBodyBytes,
                         const uint8_t *tail, size_t tailLen,
                         uint8_t **outBody, size_t *outBodySize,
                         size_t *outBodyCap), {
          if (expected > (uint64_t)maxBodyBytes) {
            return STATUS_CONST(OUT_OF_RANGE);
          }
          size_t copyTail =
              tailLen < (size_t)expected ? tailLen : (size_t)expected;
          OPSTATUS st = STATUS_CONST(SUCCESS);
          if (copyTail > 0U) {
            st = MODULE_IFUNC(Protocol, AppendBuffer)(
                outBody, outBodySize, outBodyCap, tail, copyTail, maxBodyBytes);
            if (st != STATUS_CONST(SUCCESS)) {
              return st;
            }
          }
          char scratch[MODULE_CONST(Protocol, Internal, IO_SCRATCH_BYTES)];
          while (*outBodySize < (size_t)expected) {
            size_t want = (size_t)expected - *outBodySize;
            if (want > sizeof(scratch)) {
              want = sizeof(scratch);
            }
            size_t got = 0U;
            st = MODULE_FUNC(Protocol, Transport, Read)(transport, scratch,
                                                        want, &got);
            if (st != STATUS_CONST(SUCCESS)) {
              return st;
            }
            if (got == 0U) {
              return STATUS_CONST(INCOMPLETE_SEQUENCE);
            }
            st = MODULE_IFUNC(Protocol, AppendBuffer)(
                outBody, outBodySize, outBodyCap, (const uint8_t *)scratch, got,
                maxBodyBytes);
            if (st != STATUS_CONST(SUCCESS)) {
              return st;
            }
          }
          return STATUS_CONST(SUCCESS);
        }),

        FUNCTION_INLINE(OPSTATUS, ReadUntilEof,
                        (const MODULE_TYPE(Protocol, Transport) *transport,
                         size_t maxBodyBytes, const uint8_t *tail,
                         size_t tailLen, uint8_t **outBody, size_t *outBodySize,
                         size_t *outBodyCap), {
          OPSTATUS st = STATUS_CONST(SUCCESS);
          if (tailLen > 0U) {
            st = MODULE_IFUNC(Protocol, AppendBuffer)(
                outBody, outBodySize, outBodyCap, tail, tailLen, maxBodyBytes);
            if (st != STATUS_CONST(SUCCESS)) {
              return st;
            }
          }
          char scratch[MODULE_CONST(Protocol, Internal, IO_SCRATCH_BYTES)];
          for (;;) {
            size_t got = 0U;
            st = MODULE_FUNC(Protocol, Transport, Read)(
                transport, scratch, sizeof(scratch), &got);
            if (st != STATUS_CONST(SUCCESS)) {
              return st;
            }
            if (got == 0U) {
              break;
            }
            st = MODULE_IFUNC(Protocol, AppendBuffer)(
                outBody, outBodySize, outBodyCap, (const uint8_t *)scratch, got,
                maxBodyBytes);
            if (st != STATUS_CONST(SUCCESS)) {
              return st;
            }
          }
          return STATUS_CONST(SUCCESS);
        })
    )
));

/* EOF */
