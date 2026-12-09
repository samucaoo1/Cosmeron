#include "../../Cosmeron/Modules/Compression/Compression.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct TrackingAllocContext {
  size_t activeAllocs;
  size_t activeBytes;
  size_t totalAllocs;
} TrackingAllocContext;

static OPSTATUS TrackAlloc(void *context, size_t size, size_t alignment,
                           void **outPtr) {
  TrackingAllocContext *ctx = (TrackingAllocContext *)context;
  void *ptr;
  (void)alignment;
  if (ctx == NULL || outPtr == NULL) {
    return STATUS_CONST(INVALID_ARGUMENT);
  }
  ptr = malloc(size > 0U ? size : 1U);
  if (ptr == NULL) {
    return STATUS_CONST(OUT_OF_MEMORY);
  }
  ++ctx->activeAllocs;
  ++ctx->totalAllocs;
  ctx->activeBytes += size;
  *outPtr = ptr;
  return STATUS_CONST(SUCCESS);
}

static OPSTATUS TrackRealloc(void *context, void *ptr, size_t oldSize,
                             size_t newSize, size_t alignment, void **outPtr) {
  TrackingAllocContext *ctx = (TrackingAllocContext *)context;
  void *next;
  (void)alignment;
  if (ctx == NULL || outPtr == NULL) {
    return STATUS_CONST(INVALID_ARGUMENT);
  }
  next = realloc(ptr, newSize > 0U ? newSize : 1U);
  if (next == NULL) {
    return STATUS_CONST(OUT_OF_MEMORY);
  }
  ctx->activeBytes = ctx->activeBytes - oldSize + newSize;
  *outPtr = next;
  return STATUS_CONST(SUCCESS);
}

static void TrackFree(void *context, void *ptr, size_t size) {
  TrackingAllocContext *ctx = (TrackingAllocContext *)context;
  if (ptr != NULL) {
    --ctx->activeAllocs;
    ctx->activeBytes -= size;
    free(ptr);
  }
}

static const MODULE_TYPE(Memory, Allocator_Ops) TRACKING_OPS = {
    TrackAlloc,
    TrackRealloc,
    TrackFree,
    (uint32_t)(MODULE_CONST(Memory, SUPPORTS_REALLOC) |
               MODULE_CONST(Memory, SUPPORTS_FREE))};

static void TestCodecFormatsAndLevels(void) {
  static const MODULE_ENUM(Compression, Format) formats[3] = {
      MODULE_CONST(Compression, Format, DEFLATE),
      MODULE_CONST(Compression, Format, ZLIB),
      MODULE_CONST(Compression, Format, GZIP)};
  static const int levels[4] = {
      MODULE_CONST(Compression, Level, STORE),
      MODULE_CONST(Compression, Level, FAST),
      MODULE_CONST(Compression, Level, DEFAULT),
      MODULE_CONST(Compression, Level, BEST)};
  const char sample[] =
      "Cosmeron compression round-trip payload! "
      "Cosmeron compression round-trip payload! "
      "Cosmeron compression round-trip payload! "
      "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ";
  size_t sampleSize = sizeof(sample) - 1U;
  size_t fi;
  size_t li;

  for (fi = 0U; fi < 3U; ++fi) {
    for (li = 0U; li < 4U; ++li) {
      MODULE_TYPE(Compression, Buffer) packed = {0};
      MODULE_TYPE(Compression, Buffer) unpacked = {0};
      size_t bound = 0U;
      unsigned char rawBuf[512];
      size_t rawCompSize = 0U;
      unsigned char rawOut[512];
      size_t rawOutSize = 0U;
      OPSTATUS st;

      st = MODULE_CALL(Compression, Codec, Bound,
                       (formats[fi], sampleSize, &bound));
      assert(st == STATUS_CONST(SUCCESS));
      assert(bound >= sampleSize && bound <= sizeof(rawBuf));

      st = MODULE_CALL(Compression, Codec, Compress,
                       (formats[fi], sample, sampleSize, rawBuf, sizeof(rawBuf),
                        levels[li], &rawCompSize));
      assert(st == STATUS_CONST(SUCCESS));
      assert(rawCompSize > 0U && rawCompSize <= bound);

      st = MODULE_CALL(Compression, Codec, Decompress,
                       (formats[fi], rawBuf, rawCompSize, rawOut,
                        sizeof(rawOut), &rawOutSize));
      assert(st == STATUS_CONST(SUCCESS));
      assert(rawOutSize == sampleSize);
      assert(memcmp(rawOut, sample, sampleSize) == 0);

      st = MODULE_CALL(Compression, Codec, CompressAlloc,
                       (formats[fi], sample, sampleSize, levels[li], &packed));
      assert(st == STATUS_CONST(SUCCESS));
      assert(packed.data != NULL && packed.size == rawCompSize);

      st = MODULE_CALL(Compression, Codec, DecompressAlloc,
                       (formats[fi], packed.data, packed.size, sampleSize,
                        &unpacked));
      assert(st == STATUS_CONST(SUCCESS));
      assert(unpacked.size == sampleSize);
      assert(memcmp(unpacked.data, sample, sampleSize) == 0);

      MODULE_CALL(Compression, Buffer, Free, (&unpacked));
      MODULE_CALL(Compression, Buffer, Free, (&packed));
      assert(unpacked.data == NULL && unpacked.size == 0U);
      assert(packed.data == NULL && packed.size == 0U);
    }
  }
}

static void TestDefaultLevelAndDynamicHuffman(void) {
  /* Skewed distribution + repetitive runs: DEFAULT must use dynamic Huffman
   * and compress strictly better than STORE and FAST. */
  enum { PAYLOAD_SIZE = 4096 };
  unsigned char payload[PAYLOAD_SIZE];
  MODULE_TYPE(Compression, Buffer) storeBuf = {0};
  MODULE_TYPE(Compression, Buffer) fastBuf = {0};
  MODULE_TYPE(Compression, Buffer) defBuf = {0};
  MODULE_TYPE(Compression, Buffer) outBuf = {0};
  size_t i;
  OPSTATUS st;

  for (i = 0U; i < (size_t)PAYLOAD_SIZE; ++i) {
    if ((i & 7U) != 0U) {
      payload[i] = (unsigned char)'A';
    } else {
      payload[i] = (unsigned char)((i / 8U) & 0x0FU);
    }
  }

  st = MODULE_CALL(Compression, Codec, CompressAlloc,
                   (MODULE_CONST(Compression, Format, DEFLATE), payload,
                    (size_t)PAYLOAD_SIZE, MODULE_CONST(Compression, Level, STORE),
                    &storeBuf));
  assert(st == STATUS_CONST(SUCCESS));
  st = MODULE_CALL(Compression, Codec, CompressAlloc,
                   (MODULE_CONST(Compression, Format, DEFLATE), payload,
                    (size_t)PAYLOAD_SIZE, MODULE_CONST(Compression, Level, FAST),
                    &fastBuf));
  assert(st == STATUS_CONST(SUCCESS));
  st = MODULE_CALL(Compression, Codec, CompressAlloc,
                   (MODULE_CONST(Compression, Format, DEFLATE), payload,
                    (size_t)PAYLOAD_SIZE,
                    MODULE_CONST(Compression, Level, DEFAULT), &defBuf));
  assert(st == STATUS_CONST(SUCCESS));

  assert(defBuf.size < storeBuf.size);
  assert(defBuf.size < fastBuf.size);

  st = MODULE_CALL(Compression, Codec, DecompressAlloc,
                   (MODULE_CONST(Compression, Format, DEFLATE), defBuf.data,
                    defBuf.size, (size_t)PAYLOAD_SIZE, &outBuf));
  assert(st == STATUS_CONST(SUCCESS));
  assert(outBuf.size == (size_t)PAYLOAD_SIZE);
  assert(memcmp(outBuf.data, payload, (size_t)PAYLOAD_SIZE) == 0);

  MODULE_CALL(Compression, Buffer, Free, (&storeBuf));
  MODULE_CALL(Compression, Buffer, Free, (&fastBuf));
  MODULE_CALL(Compression, Buffer, Free, (&defBuf));
  MODULE_CALL(Compression, Buffer, Free, (&outBuf));
}

static void TestIncompressibleAndSkewedLengthLimited(void) {
  /* 1. Pseudo-random incompressible bytes: should fall back to stored block */
  {
    enum { INC_SIZE = 512 };
    unsigned char raw[INC_SIZE];
    MODULE_TYPE(Compression, Buffer) packed = {0};
    MODULE_TYPE(Compression, Buffer) unpacked = {0};
    uint32_t s = UINT32_C(0x12345678);
    size_t i;
    OPSTATUS st;

    for (i = 0U; i < (size_t)INC_SIZE; ++i) {
      s = s * UINT32_C(1664525) + UINT32_C(1013904223);
      raw[i] = (unsigned char)(s >> 24U);
    }
    st = MODULE_CALL(Compression, Codec, CompressAlloc,
                     (MODULE_CONST(Compression, Format, ZLIB), raw,
                      (size_t)INC_SIZE, MODULE_CONST(Compression, Level, BEST),
                      &packed));
    assert(st == STATUS_CONST(SUCCESS));
    st = MODULE_CALL(Compression, Codec, DecompressAlloc,
                     (MODULE_CONST(Compression, Format, ZLIB), packed.data,
                      packed.size, (size_t)INC_SIZE, &unpacked));
    assert(st == STATUS_CONST(SUCCESS));
    assert(unpacked.size == (size_t)INC_SIZE);
    assert(memcmp(unpacked.data, raw, (size_t)INC_SIZE) == 0);
    MODULE_CALL(Compression, Buffer, Free, (&packed));
    MODULE_CALL(Compression, Buffer, Free, (&unpacked));
  }

  /* 2. Fibonacci-like skewed symbol frequencies (> 15 bits without limiting) */
  {
    unsigned char skewed[2500];
    size_t pos = 0U;
    unsigned int sym;
    MODULE_TYPE(Compression, Buffer) packed = {0};
    MODULE_TYPE(Compression, Buffer) unpacked = {0};
    OPSTATUS st;

    for (sym = 0U; sym < 20U && pos < sizeof(skewed); ++sym) {
      size_t rep = (size_t)1U << (sym < 10U ? sym : 10U);
      size_t k;
      for (k = 0U; k < rep && pos < sizeof(skewed); ++k) {
        skewed[pos++] = (unsigned char)(sym * 11U + (k & 1U));
      }
    }
    st = MODULE_CALL(Compression, Codec, CompressAlloc,
                     (MODULE_CONST(Compression, Format, DEFLATE), skewed, pos,
                      MODULE_CONST(Compression, Level, BEST), &packed));
    assert(st == STATUS_CONST(SUCCESS));
    st = MODULE_CALL(Compression, Codec, DecompressAlloc,
                     (MODULE_CONST(Compression, Format, DEFLATE), packed.data,
                      packed.size, pos, &unpacked));
    assert(st == STATUS_CONST(SUCCESS));
    assert(unpacked.size == pos);
    assert(memcmp(unpacked.data, skewed, pos) == 0);
    MODULE_CALL(Compression, Buffer, Free, (&packed));
    MODULE_CALL(Compression, Buffer, Free, (&unpacked));
  }
}

static void TestCodecEmptyAndLargeDynamic(void) {
  static const MODULE_ENUM(Compression, Format) formats[3] = {
      MODULE_CONST(Compression, Format, DEFLATE),
      MODULE_CONST(Compression, Format, ZLIB),
      MODULE_CONST(Compression, Format, GZIP)};
  size_t fi;

  /* Empty input round-trip across all formats */
  for (fi = 0U; fi < 3U; ++fi) {
    MODULE_TYPE(Compression, Buffer) packed = {0};
    MODULE_TYPE(Compression, Buffer) unpacked = {0};
    OPSTATUS st;

    st = MODULE_CALL(Compression, Codec, CompressAlloc,
                     (formats[fi], NULL, 0U,
                      MODULE_CONST(Compression, Level, DEFAULT), &packed));
    assert(st == STATUS_CONST(SUCCESS));
    assert(packed.data != NULL && packed.size > 0U);

    st = MODULE_CALL(Compression, Codec, DecompressAlloc,
                     (formats[fi], packed.data, packed.size, 64U, &unpacked));
    assert(st == STATUS_CONST(SUCCESS));
    assert(unpacked.size == 0U);

    MODULE_CALL(Compression, Buffer, Free, (&unpacked));
    MODULE_CALL(Compression, Buffer, Free, (&packed));
  }

  /* Larger multi-pattern payload (> 4096 bytes) to exercise dynamic Huffman & growth */
  {
    enum { LARGE_SIZE = 12000 };
    unsigned char largeInput[LARGE_SIZE];
    MODULE_TYPE(Compression, Buffer) packed = {0};
    MODULE_TYPE(Compression, Buffer) unpacked = {0};
    size_t i;
    OPSTATUS st;

    for (i = 0U; i < (size_t)LARGE_SIZE; ++i) {
      largeInput[i] = (unsigned char)(((i * 7U) + (i / 13U)) & 0x3FU);
    }

    st = MODULE_CALL(Compression, Codec, CompressAlloc,
                     (MODULE_CONST(Compression, Format, GZIP), largeInput,
                      (size_t)LARGE_SIZE, MODULE_CONST(Compression, Level, BEST),
                      &packed));
    assert(st == STATUS_CONST(SUCCESS));
    assert(packed.size < (size_t)LARGE_SIZE);

    st = MODULE_CALL(Compression, Codec, DecompressAlloc,
                     (MODULE_CONST(Compression, Format, GZIP), packed.data,
                      packed.size, (size_t)LARGE_SIZE, &unpacked));
    assert(st == STATUS_CONST(SUCCESS));
    assert(unpacked.size == (size_t)LARGE_SIZE);
    assert(memcmp(unpacked.data, largeInput, (size_t)LARGE_SIZE) == 0);

    MODULE_CALL(Compression, Buffer, Free, (&unpacked));
    MODULE_CALL(Compression, Buffer, Free, (&packed));
  }
}

static void TestCodecGzipOptionalHeadersAndErrors(void) {
  const char part1[] = "Hello ";
  const char part2[] = "GZIP!";
  MODULE_TYPE(Compression, Buffer) b1 = {0};
  MODULE_TYPE(Compression, Buffer) b2 = {0};
  unsigned char combined[256];
  unsigned char out[64];
  size_t outSize = 0U;
  size_t bound = 0U;
  OPSTATUS st;

  st = MODULE_CALL(Compression, Codec, CompressAlloc,
                   (MODULE_CONST(Compression, Format, GZIP), part1,
                    sizeof(part1) - 1U, MODULE_CONST(Compression, Level, FAST),
                    &b1));
  assert(st == STATUS_CONST(SUCCESS));
  st = MODULE_CALL(Compression, Codec, CompressAlloc,
                   (MODULE_CONST(Compression, Format, GZIP), part2,
                    sizeof(part2) - 1U, MODULE_CONST(Compression, Level, FAST),
                    &b2));
  assert(st == STATUS_CONST(SUCCESS));
  assert(b1.size + b2.size <= sizeof(combined));
  memcpy(combined, b1.data, b1.size);
  memcpy(combined + b1.size, b2.data, b2.size);

  st = MODULE_CALL(Compression, Codec, Decompress,
                   (MODULE_CONST(Compression, Format, GZIP), combined,
                    b1.size + b2.size, out, sizeof(out), &outSize));
  assert(st == STATUS_CONST(SUCCESS));
  assert(outSize == (sizeof(part1) - 1U) + (sizeof(part2) - 1U));
  assert(memcmp(out, "Hello GZIP!", outSize) == 0);

  /* GZIP with FEXTRA + FNAME + FCOMMENT + FHCRC */
  {
    unsigned char gzWithOpts[256];
    size_t pos = 0U;
    uint32_t hcrc;
    memcpy(gzWithOpts, b2.data, 10U);
    gzWithOpts[3] = 0x1EU; /* FHCRC | FEXTRA | FNAME | FCOMMENT */
    pos = 10U;
    gzWithOpts[pos++] = 2U;
    gzWithOpts[pos++] = 0U;
    gzWithOpts[pos++] = 'X';
    gzWithOpts[pos++] = 'Y';
    memcpy(gzWithOpts + pos, "file.txt", 9U);
    pos += 9U;
    memcpy(gzWithOpts + pos, "note", 5U);
    pos += 5U;
    hcrc = MODULE_FUNC(Security, CRC32, ComputeUInt32)(0U, gzWithOpts, pos);
    gzWithOpts[pos++] = (unsigned char)(hcrc & 0xFFU);
    gzWithOpts[pos++] = (unsigned char)((hcrc >> 8U) & 0xFFU);
    memcpy(gzWithOpts + pos, b2.data + 10U, b2.size - 10U);
    pos += b2.size - 10U;

    st = MODULE_CALL(Compression, Codec, Decompress,
                     (MODULE_CONST(Compression, Format, GZIP), gzWithOpts, pos,
                      out, sizeof(out), &outSize));
    assert(st == STATUS_CONST(SUCCESS));
    assert(outSize == sizeof(part2) - 1U);
    assert(memcmp(out, part2, outSize) == 0);

    /* Corrupt FHCRC */
    gzWithOpts[pos - (b2.size - 10U) - 1U] ^= 0x01U;
    st = MODULE_CALL(Compression, Codec, Decompress,
                     (MODULE_CONST(Compression, Format, GZIP), gzWithOpts, pos,
                      out, sizeof(out), &outSize));
    assert(st == STATUS_CONST(INVALID_SEQUENCE));
  }

  /* Corrupted trailer CRC */
  combined[b1.size - 8U] ^= 0xFFU;
  st = MODULE_CALL(Compression, Codec, Decompress,
                   (MODULE_CONST(Compression, Format, GZIP), combined,
                    b1.size + b2.size, out, sizeof(out), &outSize));
  assert(st == STATUS_CONST(INVALID_SEQUENCE));

  /* Truncated stream */
  st = MODULE_CALL(Compression, Codec, Decompress,
                   (MODULE_CONST(Compression, Format, GZIP), b2.data,
                    b2.size - 1U, out, sizeof(out), &outSize));
  assert(st == STATUS_CONST(INCOMPLETE_SEQUENCE));

  /* Insufficient output space */
  st = MODULE_CALL(Compression, Codec, Decompress,
                   (MODULE_CONST(Compression, Format, GZIP), b2.data, b2.size,
                    out, 2U, &outSize));
  assert(st == STATUS_CONST(INSUFFICIENT_SPACE));

  /* Invalid arguments & overlap */
  st = MODULE_CALL(Compression, Codec, Bound,
                   ((MODULE_ENUM(Compression, Format))99, 10U, &bound));
  assert(st == STATUS_CONST(INVALID_ARGUMENT));
  st = MODULE_CALL(Compression, Codec, Compress,
                   (MODULE_CONST(Compression, Format, DEFLATE), out, 4U, out,
                    sizeof(out), MODULE_CONST(Compression, Level, DEFAULT),
                    &outSize));
  assert(st == STATUS_CONST(INVALID_ARGUMENT));
  st = MODULE_CALL(Compression, Codec, Compress,
                   (MODULE_CONST(Compression, Format, DEFLATE), part1,
                    sizeof(part1) - 1U, out, sizeof(out), 99, &outSize));
  assert(st == STATUS_CONST(INVALID_ARGUMENT));

  /* ZLIB FDICT not supported */
  {
    const unsigned char fdictZlib[6] = {0x78U, 0x20U, 0U, 0U, 0U, 0U};
    st = MODULE_CALL(Compression, Codec, Decompress,
                     (MODULE_CONST(Compression, Format, ZLIB), fdictZlib,
                      sizeof(fdictZlib), out, sizeof(out), &outSize));
    assert(st == STATUS_CONST(NOT_SUPPORTED));
  }

  /* Incomplete dynamic Huffman tree rejected (hlit=257, hdist=1, hclen=4,
   * code lengths=[1,0,0,0] -> incomplete code length tree) */
  {
    const unsigned char incompleteDeflate[4] = {0x05U, 0x00U, 0x20U, 0x00U};
    st = MODULE_CALL(Compression, Codec, Decompress,
                     (MODULE_CONST(Compression, Format, DEFLATE),
                      incompleteDeflate, sizeof(incompleteDeflate), out,
                      sizeof(out), &outSize));
    assert(st == STATUS_CONST(INVALID_SEQUENCE));
  }

  MODULE_CALL(Compression, Buffer, Free, (&b1));
  MODULE_CALL(Compression, Buffer, Free, (&b2));
}

static void TestZipRoundTripAndValidation(void) {
  MODULE_TYPE(Compression, ZipWriter) writer = {0};
  MODULE_TYPE(Compression, ZipReader) reader = {0};
  MODULE_TYPE(Compression, Buffer) archive = {0};
  MODULE_TYPE(Compression, ZipEntry) entry = {0};
  MODULE_TYPE(Compression, Buffer) extracted = {0};
  const char alpha[] = "Alpha payload repeated Alpha payload repeated!";
  const char beta[] = "Beta stored!";
  size_t count = 0U;
  size_t idx = 0U;
  char nameBuf[64];
  size_t nameLen = 0U;
  unsigned char extractBuf[128];
  size_t extractLen = 0U;
  OPSTATUS st;

  st = MODULE_CALL(Compression, ZipWriter, Create, (&writer));
  assert(st == STATUS_CONST(SUCCESS));

  /* Reject path traversal / invalid entry names */
  st = MODULE_CALL(Compression, ZipWriter, Add,
                   (&writer, "../escape.txt", alpha, sizeof(alpha) - 1U,
                    MODULE_CONST(Compression, Level, DEFAULT)));
  assert(st == STATUS_CONST(INVALID_ARGUMENT));
  st = MODULE_CALL(Compression, ZipWriter, Add,
                   (&writer, "/abs.txt", alpha, sizeof(alpha) - 1U,
                    MODULE_CONST(Compression, Level, DEFAULT)));
  assert(st == STATUS_CONST(INVALID_ARGUMENT));

  st = MODULE_CALL(Compression, ZipWriter, Add,
                   (&writer, "dir/", NULL, 0U,
                    MODULE_CONST(Compression, Level, STORE)));
  assert(st == STATUS_CONST(SUCCESS));
  st = MODULE_CALL(Compression, ZipWriter, Add,
                   (&writer, "dir/alpha.txt", alpha, sizeof(alpha) - 1U,
                    MODULE_CONST(Compression, Level, BEST)));
  assert(st == STATUS_CONST(SUCCESS));
  st = MODULE_CALL(Compression, ZipWriter, Add,
                   (&writer, "beta.bin", beta, sizeof(beta) - 1U,
                    MODULE_CONST(Compression, Level, STORE)));
  assert(st == STATUS_CONST(SUCCESS));

  st = MODULE_CALL(Compression, ZipWriter, Finish, (&writer, &archive));
  assert(st == STATUS_CONST(SUCCESS));
  assert(writer.native == NULL);
  assert(archive.data != NULL && archive.size > 0U);

  st = MODULE_CALL(Compression, ZipReader, Open,
                   (&reader, archive.data, archive.size));
  assert(st == STATUS_CONST(SUCCESS));

  st = MODULE_CALL(Compression, ZipReader, Count, (&reader, &count));
  assert(st == STATUS_CONST(SUCCESS));
  assert(count == 3U);

  st = MODULE_CALL(Compression, ZipReader, Entry, (&reader, 0U, &entry));
  assert(st == STATUS_CONST(SUCCESS));
  assert(entry.directory && entry.supported && entry.size == 0U);

  st = MODULE_CALL(Compression, ZipReader, Find,
                   (&reader, "dir/alpha.txt", &idx));
  assert(st == STATUS_CONST(SUCCESS));
  assert(idx == 1U);

  st = MODULE_CALL(Compression, ZipReader, Name,
                   (&reader, idx, nameBuf, sizeof(nameBuf), &nameLen));
  assert(st == STATUS_CONST(SUCCESS));
  assert(nameLen == strlen("dir/alpha.txt"));
  assert(strcmp(nameBuf, "dir/alpha.txt") == 0);

  st = MODULE_CALL(Compression, ZipReader, Extract,
                   (&reader, idx, extractBuf, sizeof(extractBuf), &extractLen));
  assert(st == STATUS_CONST(SUCCESS));
  assert(extractLen == sizeof(alpha) - 1U);
  assert(memcmp(extractBuf, alpha, extractLen) == 0);

  st = MODULE_CALL(Compression, ZipReader, ExtractAlloc,
                   (&reader, 2U, 256U, &extracted));
  assert(st == STATUS_CONST(SUCCESS));
  assert(extracted.size == sizeof(beta) - 1U);
  assert(memcmp(extracted.data, beta, extracted.size) == 0);

  /* Error cases */
  st = MODULE_CALL(Compression, ZipReader, Find,
                   (&reader, "missing.txt", &idx));
  assert(st == STATUS_CONST(NOT_FOUND));
  st = MODULE_CALL(Compression, ZipReader, Entry, (&reader, 99U, &entry));
  assert(st == STATUS_CONST(OUT_OF_RANGE));
  st = MODULE_CALL(Compression, ZipReader, Extract,
                   (&reader, 1U, extractBuf, 4U, &extractLen));
  assert(st == STATUS_CONST(INSUFFICIENT_SPACE));

  MODULE_CALL(Compression, Buffer, Free, (&extracted));
  MODULE_CALL(Compression, ZipReader, Close, (&reader));
  assert(reader.native == NULL);
  MODULE_CALL(Compression, Buffer, Free, (&archive));

  /* Discard test */
  st = MODULE_CALL(Compression, ZipWriter, Create, (&writer));
  assert(st == STATUS_CONST(SUCCESS));
  st = MODULE_CALL(Compression, ZipWriter, Add,
                   (&writer, "tmp.txt", beta, sizeof(beta) - 1U,
                    MODULE_CONST(Compression, Level, FAST)));
  assert(st == STATUS_CONST(SUCCESS));
  MODULE_CALL(Compression, ZipWriter, Discard, (&writer));
  assert(writer.native == NULL);
}

static void WriteU16(unsigned char *p, uint16_t v) {
  p[0] = (unsigned char)(v & 0xFFU);
  p[1] = (unsigned char)((v >> 8U) & 0xFFU);
}

static void WriteU32(unsigned char *p, uint32_t v) {
  p[0] = (unsigned char)(v & 0xFFU);
  p[1] = (unsigned char)((v >> 8U) & 0xFFU);
  p[2] = (unsigned char)((v >> 16U) & 0xFFU);
  p[3] = (unsigned char)((v >> 24U) & 0xFFU);
}

static void WriteU64(unsigned char *p, uint64_t v) {
  WriteU32(p, (uint32_t)v);
  WriteU32(p + 4, (uint32_t)(v >> 32U));
}

static void TestZip64AndTruncatedEocd(void) {
  /* 1. Truncated ZIP64: count64 == UINT16_MAX without ZIP64 locator -> NOT_SUPPORTED */
  {
    unsigned char fakeEocd[22];
    MODULE_TYPE(Compression, ZipReader) reader = {0};
    OPSTATUS st;
    memset(fakeEocd, 0, sizeof(fakeEocd));
    WriteU32(fakeEocd, UINT32_C(0x06054B50));
    WriteU16(fakeEocd + 8, UINT16_MAX);
    WriteU16(fakeEocd + 10, UINT16_MAX);
    st = MODULE_CALL(Compression, ZipReader, Open,
                     (&reader, fakeEocd, sizeof(fakeEocd)));
    assert(st == STATUS_CONST(NOT_SUPPORTED));
  }

  /* 2. Synthetic valid empty ZIP64 archive (ZIP64 EOCD + ZIP64 Locator + EOCD) */
  {
    unsigned char zip64[56 + 20 + 22];
    MODULE_TYPE(Compression, ZipReader) reader = {0};
    size_t count = 99U;
    OPSTATUS st;
    memset(zip64, 0, sizeof(zip64));
    /* ZIP64 EOCD at 0 */
    WriteU32(zip64, UINT32_C(0x06064B50));
    WriteU64(zip64 + 4, 44U);
    WriteU16(zip64 + 12, 45U);
    WriteU16(zip64 + 14, 45U);
    /* ZIP64 Locator at 56 */
    WriteU32(zip64 + 56, UINT32_C(0x07064B50));
    WriteU64(zip64 + 56 + 8, 0U);
    WriteU32(zip64 + 56 + 16, 1U);
    /* EOCD at 76 */
    WriteU32(zip64 + 76, UINT32_C(0x06054B50));
    WriteU16(zip64 + 76 + 8, UINT16_MAX);
    WriteU16(zip64 + 76 + 10, UINT16_MAX);
    WriteU32(zip64 + 76 + 12, UINT32_MAX);
    WriteU32(zip64 + 76 + 16, UINT32_MAX);

    st = MODULE_CALL(Compression, ZipReader, Open,
                     (&reader, zip64, sizeof(zip64)));
    assert(st == STATUS_CONST(SUCCESS));
    st = MODULE_CALL(Compression, ZipReader, Count, (&reader, &count));
    assert(st == STATUS_CONST(SUCCESS));
    assert(count == 0U);
    MODULE_CALL(Compression, ZipReader, Close, (&reader));
  }
}

static void TestCustomTrackingAllocator(void) {
  TrackingAllocContext ctx = {0};
  MODULE_TYPE(Memory, Allocator) alloc = {&ctx, &TRACKING_OPS};
  MODULE_TYPE(Compression, Buffer) packed = {0};
  MODULE_TYPE(Compression, Buffer) unpacked = {0};
  MODULE_TYPE(Compression, ZipWriter) writer = {0};
  MODULE_TYPE(Compression, ZipReader) reader = {0};
  MODULE_TYPE(Compression, Buffer) archive = {0};
  MODULE_TYPE(Compression, Buffer) extracted = {0};
  const char msg[] = "Allocator tracking payload Allocator tracking payload!";
  OPSTATUS st;

  st = MODULE_CALL(Compression, Codec, CompressAllocWithAllocator,
                   (MODULE_CONST(Compression, Format, ZLIB), msg,
                    sizeof(msg) - 1U, MODULE_CONST(Compression, Level, DEFAULT),
                    &alloc, &packed));
  assert(st == STATUS_CONST(SUCCESS));
  assert(ctx.activeAllocs > 0U);

  st = MODULE_CALL(Compression, Codec, DecompressAllocWithAllocator,
                   (MODULE_CONST(Compression, Format, ZLIB), packed.data,
                    packed.size, sizeof(msg) - 1U, &alloc, &unpacked));
  assert(st == STATUS_CONST(SUCCESS));
  assert(unpacked.size == sizeof(msg) - 1U);
  assert(memcmp(unpacked.data, msg, unpacked.size) == 0);

  MODULE_CALL(Compression, Buffer, Free, (&packed));
  MODULE_CALL(Compression, Buffer, Free, (&unpacked));
  assert(ctx.activeAllocs == 0U && ctx.activeBytes == 0U);

  st = MODULE_CALL(Compression, ZipWriter, CreateWithAllocator,
                   (&writer, &alloc));
  assert(st == STATUS_CONST(SUCCESS));
  st = MODULE_CALL(Compression, ZipWriter, Add,
                   (&writer, "item.txt", msg, sizeof(msg) - 1U,
                    MODULE_CONST(Compression, Level, DEFAULT)));
  assert(st == STATUS_CONST(SUCCESS));
  st = MODULE_CALL(Compression, ZipWriter, Finish, (&writer, &archive));
  assert(st == STATUS_CONST(SUCCESS));

  st = MODULE_CALL(Compression, ZipReader, OpenWithAllocator,
                   (&reader, archive.data, archive.size, &alloc));
  assert(st == STATUS_CONST(SUCCESS));
  st = MODULE_CALL(Compression, ZipReader, ExtractAllocWithAllocator,
                   (&reader, 0U, 256U, &alloc, &extracted));
  assert(st == STATUS_CONST(SUCCESS));
  assert(extracted.size == sizeof(msg) - 1U);
  assert(memcmp(extracted.data, msg, extracted.size) == 0);

  MODULE_CALL(Compression, Buffer, Free, (&extracted));
  MODULE_CALL(Compression, ZipReader, Close, (&reader));
  MODULE_CALL(Compression, Buffer, Free, (&archive));
  assert(ctx.totalAllocs > 0U);
  assert(ctx.activeAllocs == 0U && ctx.activeBytes == 0U);
}

static void TestFileRoundTrip(void) {
  const char *srcPath = ".compression_test_src.tmp";
  const char *gzPath = ".compression_test_out.gz.tmp";
  const char *dstPath = ".compression_test_dst.tmp";
  const char payload[] =
      "File-level compression & decompression verification line.\n"
      "File-level compression & decompression verification line.\n";
  size_t payloadSize = sizeof(payload) - 1U;
  void *loaded = NULL;
  size_t loadedSize = 0U;
  OPSTATUS st;

  st = MODULE_CALL(File, Content, SaveAtomic, (srcPath, payload, payloadSize));
  assert(st == STATUS_CONST(SUCCESS));

  st = MODULE_CALL(Compression, File, Compress,
                   (MODULE_CONST(Compression, Format, GZIP), srcPath, gzPath,
                    MODULE_CONST(Compression, Level, DEFAULT), 4096U));
  assert(st == STATUS_CONST(SUCCESS));

  /* Exceeding maxOutput fails cleanly */
  st = MODULE_CALL(Compression, File, Decompress,
                   (MODULE_CONST(Compression, Format, GZIP), gzPath, dstPath,
                    4096U, 8U));
  assert(st == STATUS_CONST(INSUFFICIENT_SPACE));

  st = MODULE_CALL(Compression, File, Decompress,
                   (MODULE_CONST(Compression, Format, GZIP), gzPath, dstPath,
                    4096U, 4096U));
  assert(st == STATUS_CONST(SUCCESS));

  st = MODULE_CALL(File, Content, Load, (dstPath, &loaded, &loadedSize));
  assert(st == STATUS_CONST(SUCCESS));
  assert(loadedSize == payloadSize);
  assert(memcmp(loaded, payload, payloadSize) == 0);
  {
    MODULE_TYPE(Memory, Allocator) defAlloc =
        MODULE_CALL(Memory, Allocator, Default, ());
    MODULE_CALL(Memory, Allocator, Free, (&defAlloc, loaded, loadedSize));
  }

  (void)MODULE_CALL(File, Entry, Remove, (srcPath));
  (void)MODULE_CALL(File, Entry, Remove, (gzPath));
  (void)MODULE_CALL(File, Entry, Remove, (dstPath));
}

int main(void) {
  TestCodecFormatsAndLevels();
  TestDefaultLevelAndDynamicHuffman();
  TestIncompressibleAndSkewedLengthLimited();
  TestCodecEmptyAndLargeDynamic();
  TestCodecGzipOptionalHeadersAndErrors();
  TestZipRoundTripAndValidation();
  TestZip64AndTruncatedEocd();
  TestCustomTrackingAllocator();
  TestFileRoundTrip();
  printf("Compression tests passed.\n");
  return 0;
}
