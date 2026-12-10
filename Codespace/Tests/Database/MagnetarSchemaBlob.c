#include "../../Cosmeron/Modules/Database/Database.h"
#include "../../Cosmeron/Modules/File/File.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if OS_WINDOWS
#include <windows.h>
#elif !OS_WASI
#include <unistd.h>
#endif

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
  if (ctx == NULL || ptr == NULL) {
    return;
  }
  assert(ctx->activeAllocs > 0U);
  assert(ctx->activeBytes >= size);
  --ctx->activeAllocs;
  ctx->activeBytes -= size;
  free(ptr);
}

static MODULE_TYPE(Memory, Allocator_Ops) kTrackOps = {
    TrackAlloc, TrackRealloc, TrackFree,
    (uint32_t)MODULE_CONST(Memory, SUPPORTS_REALLOC) |
        (uint32_t)MODULE_CONST(Memory, SUPPORTS_FREE)};

static MODULE_TYPE(Memory, Allocator) MakeTrackingAllocator(
    TrackingAllocContext *ctx) {
  MODULE_TYPE(Memory, Allocator) alloc;
  alloc.context = ctx;
  alloc.ops = &kTrackOps;
  return alloc;
}

static char gTestRoot[512];
static char kTestDbPath[512];

static void InitTestPaths(void) {
  char tmpDir[384];
  char leaf[96];
  size_t req = 0U;
  unsigned long pid = 0UL;
  assert(MODULE_CALL(File, Path, TempDir, (tmpDir, sizeof(tmpDir), &req)) ==
         STATUS_CONST(SUCCESS));
#if OS_WINDOWS
  pid = (unsigned long)GetCurrentProcessId();
#elif !OS_WASI
  pid = (unsigned long)getpid();
#endif
  snprintf(leaf, sizeof(leaf), "cosmeron_magnetar_schema_blob_%lu", pid);
  assert(MODULE_CALL(File, Path, Join,
                     (tmpDir, leaf, gTestRoot, sizeof(gTestRoot), &req)) ==
         STATUS_CONST(SUCCESS));
  (void)MODULE_CALL(File, Directory, RemoveAll, (gTestRoot));
  assert(MODULE_CALL(File, Directory, CreateAll, (gTestRoot)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(File, Path, Join,
                     (gTestRoot, "schema_blob_test.mgtr", kTestDbPath,
                      sizeof(kTestDbPath), &req)) == STATUS_CONST(SUCCESS));
}

static void CleanupTestRoot(void) {
  (void)MODULE_CALL(File, Directory, RemoveAll, (gTestRoot));
}

static void CleanupTestFile(void) { (void)remove(kTestDbPath); }

static void FlipByteInFile(const char *path, long offset) {
  FILE *f = fopen(path, "r+b");
  int ch;
  assert(f != NULL);
  assert(fseek(f, offset, SEEK_SET) == 0);
  ch = fgetc(f);
  assert(ch != EOF);
  assert(fseek(f, offset, SEEK_SET) == 0);
  assert(fputc((unsigned char)(ch ^ 0xFF), f) != EOF);
  assert(fclose(f) == 0);
}

static void TestBlobArena(void) {
  TrackingAllocContext allocCtx = {0};
  MODULE_TYPE(Database, MagnetarPager) pager = {0};
  MODULE_TYPE(Database, MagnetarPagerOptions) opts =
      MODULE_FUNC(Database, MagnetarPager, DefaultOptions)();
  MODULE_TYPE(Database, MagnetarBlobRef) emptyRef;
  MODULE_TYPE(Database, MagnetarBlobRef) smallRef;
  MODULE_TYPE(Database, MagnetarBlobRef) exactRef;
  MODULE_TYPE(Database, MagnetarBlobRef) bigRef;
  MODULE_TYPE(Database, MagnetarTextRef) textRef;
  unsigned char smallIn[100];
  unsigned char exactIn[4056];
  unsigned char bigIn[20000];
  unsigned char readBuf[20000];
  char textBuf[64];
  size_t outLen = 0U;

  CleanupTestFile();
  opts.allocator = MakeTrackingAllocator(&allocCtx);
  assert(MODULE_FUNC(Database, MagnetarPager, Open)(&pager, kTestDbPath,
                                                    &opts) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarPager, BeginWrite)(&pager) ==
         STATUS_CONST(SUCCESS));

  for (size_t i = 0U; i < sizeof(smallIn); ++i) {
    smallIn[i] = (unsigned char)(i * 3U + 1U);
  }
  for (size_t i = 0U; i < sizeof(exactIn); ++i) {
    exactIn[i] = (unsigned char)(i ^ 0x5AU);
  }
  {
    uint32_t rng = 0x12345678U;
    for (size_t i = 0U; i < sizeof(bigIn); ++i) {
      rng ^= rng << 13U;
      rng ^= rng >> 17U;
      rng ^= rng << 5U;
      bigIn[i] = (unsigned char)(rng & 0xFFU);
    }
  }

  assert(MODULE_FUNC(Database, MagnetarBlob, Write)(&pager, smallIn, 0U,
                                                    &emptyRef) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarBlob, IsEmpty)(emptyRef));

  assert(MODULE_FUNC(Database, MagnetarBlob, Write)(
             &pager, smallIn, sizeof(smallIn), &smallRef) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarBlob, Write)(
             &pager, exactIn, sizeof(exactIn), &exactRef) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarBlob, Write)(
             &pager, bigIn, sizeof(bigIn), &bigRef) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarBlob, WriteText)(
             &pager, "Magnetar Struct DB", &textRef) ==
         STATUS_CONST(SUCCESS));

  assert(MODULE_FUNC(Database, MagnetarPager, CommitWrite)(&pager) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarPager, Close)(&pager) ==
         STATUS_CONST(SUCCESS));

  /* Reopen and read back */
  assert(MODULE_FUNC(Database, MagnetarPager, Open)(&pager, kTestDbPath,
                                                    &opts) ==
         STATUS_CONST(SUCCESS));

  assert(MODULE_FUNC(Database, MagnetarBlob, Read)(
             &pager, emptyRef, readBuf, sizeof(readBuf), &outLen) ==
         STATUS_CONST(SUCCESS));
  assert(outLen == 0U);

  assert(MODULE_FUNC(Database, MagnetarBlob, Read)(&pager, smallRef, readBuf,
                                                   10U, &outLen) ==
         STATUS_CONST(INSUFFICIENT_SPACE));
  assert(outLen == sizeof(smallIn));
  assert(MODULE_FUNC(Database, MagnetarBlob, Read)(
             &pager, smallRef, readBuf, sizeof(readBuf), &outLen) ==
         STATUS_CONST(SUCCESS));
  assert(outLen == sizeof(smallIn));
  assert(memcmp(readBuf, smallIn, sizeof(smallIn)) == 0);

  assert(MODULE_FUNC(Database, MagnetarBlob, Read)(
             &pager, exactRef, readBuf, sizeof(readBuf), &outLen) ==
         STATUS_CONST(SUCCESS));
  assert(outLen == sizeof(exactIn));
  assert(memcmp(readBuf, exactIn, sizeof(exactIn)) == 0);

  assert(MODULE_FUNC(Database, MagnetarBlob, Read)(
             &pager, bigRef, readBuf, sizeof(readBuf), &outLen) ==
         STATUS_CONST(SUCCESS));
  assert(outLen == sizeof(bigIn));
  assert(memcmp(readBuf, bigIn, sizeof(bigIn)) == 0);

  assert(MODULE_FUNC(Database, MagnetarBlob, ReadText)(
             &pager, textRef, textBuf, 10U, &outLen) ==
         STATUS_CONST(INSUFFICIENT_SPACE));
  assert(outLen == 18U);
  assert(MODULE_FUNC(Database, MagnetarBlob, ReadText)(
             &pager, textRef, textBuf, sizeof(textBuf), &outLen) ==
         STATUS_CONST(SUCCESS));
  assert(outLen == 18U);
  assert(strcmp(textBuf, "Magnetar Struct DB") == 0);

  /* Free bigRef and textRef, verify reclamation */
  assert(MODULE_FUNC(Database, MagnetarPager, BeginWrite)(&pager) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarBlob, Free)(&pager, bigRef) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarBlob, FreeText)(&pager, textRef) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarPager, CommitWrite)(&pager) ==
         STATUS_CONST(SUCCESS));
  {
    MODULE_TYPE(Database, MagnetarPagerStats) stats = {0};
    assert(MODULE_FUNC(Database, MagnetarPager, Stats)(&pager, &stats) ==
           STATUS_CONST(SUCCESS));
    assert(stats.freePageCount >= 6U); /* 5 pages for bigRef + 1 for textRef */
  }
  assert(MODULE_FUNC(Database, MagnetarPager, Close)(&pager) ==
         STATUS_CONST(SUCCESS));

  /* Corrupt smallRef page on disk and verify CRC32C failure */
  FlipByteInFile(kTestDbPath, (long)(smallRef.pageId * 4096U + 60U));
  assert(MODULE_FUNC(Database, MagnetarPager, Open)(&pager, kTestDbPath,
                                                    &opts) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarBlob, Read)(
             &pager, smallRef, readBuf, sizeof(readBuf), &outLen) ==
         STATUS_CONST(INVALID_SEQUENCE));
  assert(MODULE_FUNC(Database, MagnetarPager, Close)(&pager) ==
         STATUS_CONST(SUCCESS));

  assert(allocCtx.activeAllocs == 0U);
  assert(allocCtx.activeBytes == 0U);
  CleanupTestFile();
}

typedef struct AllTypesRecord {
  bool b;
  int8_t i8;
  uint8_t u8;
  int16_t i16;
  uint16_t u16;
  int32_t i32;
  uint32_t u32;
  int64_t i64;
  uint64_t u64;
  float f32;
  double f64;
  char text[16];
  unsigned char raw[4];
  MODULE_TYPE(Database, MagnetarTextRef) tref;
  MODULE_TYPE(Database, MagnetarBlobRef) bref;
} AllTypesRecord;

static void TestSchemaValidateAndRecordCodec(void) {
  const MODULE_TYPE(Database, MagnetarFieldDesc) fields[] = {
      {"b", (uint16_t)MODULE_CONST(Database, MagnetarFieldType, BOOL),
       (uint16_t)MODULE_CONST(Database, MagnetarFieldFlag, PLAIN),
       (uint32_t)offsetof(AllTypesRecord, b), (uint32_t)sizeof(bool)},
      {"i8", (uint16_t)MODULE_CONST(Database, MagnetarFieldType, I8),
       (uint16_t)MODULE_CONST(Database, MagnetarFieldFlag, PLAIN),
       (uint32_t)offsetof(AllTypesRecord, i8), (uint32_t)sizeof(int8_t)},
      {"u8", (uint16_t)MODULE_CONST(Database, MagnetarFieldType, U8),
       (uint16_t)MODULE_CONST(Database, MagnetarFieldFlag, PLAIN),
       (uint32_t)offsetof(AllTypesRecord, u8), (uint32_t)sizeof(uint8_t)},
      {"i16", (uint16_t)MODULE_CONST(Database, MagnetarFieldType, I16),
       (uint16_t)MODULE_CONST(Database, MagnetarFieldFlag, PLAIN),
       (uint32_t)offsetof(AllTypesRecord, i16), (uint32_t)sizeof(int16_t)},
      {"u16", (uint16_t)MODULE_CONST(Database, MagnetarFieldType, U16),
       (uint16_t)MODULE_CONST(Database, MagnetarFieldFlag, PLAIN),
       (uint32_t)offsetof(AllTypesRecord, u16), (uint32_t)sizeof(uint16_t)},
      {"i32", (uint16_t)MODULE_CONST(Database, MagnetarFieldType, I32),
       (uint16_t)MODULE_CONST(Database, MagnetarFieldFlag, INDEX),
       (uint32_t)offsetof(AllTypesRecord, i32), (uint32_t)sizeof(int32_t)},
      {"u32", (uint16_t)MODULE_CONST(Database, MagnetarFieldType, U32),
       (uint16_t)MODULE_CONST(Database, MagnetarFieldFlag, PLAIN),
       (uint32_t)offsetof(AllTypesRecord, u32), (uint32_t)sizeof(uint32_t)},
      {"i64", (uint16_t)MODULE_CONST(Database, MagnetarFieldType, I64),
       (uint16_t)MODULE_CONST(Database, MagnetarFieldFlag, PLAIN),
       (uint32_t)offsetof(AllTypesRecord, i64), (uint32_t)sizeof(int64_t)},
      {"u64", (uint16_t)MODULE_CONST(Database, MagnetarFieldType, U64),
       (uint16_t)MODULE_CONST(Database, MagnetarFieldFlag, KEY) |
           (uint16_t)MODULE_CONST(Database, MagnetarFieldFlag, AUTO_ID),
       (uint32_t)offsetof(AllTypesRecord, u64), (uint32_t)sizeof(uint64_t)},
      {"f32", (uint16_t)MODULE_CONST(Database, MagnetarFieldType, F32),
       (uint16_t)MODULE_CONST(Database, MagnetarFieldFlag, PLAIN),
       (uint32_t)offsetof(AllTypesRecord, f32), (uint32_t)sizeof(float)},
      {"f64", (uint16_t)MODULE_CONST(Database, MagnetarFieldType, F64),
       (uint16_t)MODULE_CONST(Database, MagnetarFieldFlag, INDEX),
       (uint32_t)offsetof(AllTypesRecord, f64), (uint32_t)sizeof(double)},
      {"text", (uint16_t)MODULE_CONST(Database, MagnetarFieldType, FIXED_TEXT),
       (uint16_t)MODULE_CONST(Database, MagnetarFieldFlag, UNIQUE),
       (uint32_t)offsetof(AllTypesRecord, text), 16U},
      {"raw", (uint16_t)MODULE_CONST(Database, MagnetarFieldType, FIXED_BYTES),
       (uint16_t)MODULE_CONST(Database, MagnetarFieldFlag, PLAIN),
       (uint32_t)offsetof(AllTypesRecord, raw), 4U},
      {"tref", (uint16_t)MODULE_CONST(Database, MagnetarFieldType, TEXT_REF),
       (uint16_t)MODULE_CONST(Database, MagnetarFieldFlag, PLAIN),
       (uint32_t)offsetof(AllTypesRecord, tref),
       (uint32_t)sizeof(MODULE_TYPE(Database, MagnetarTextRef))},
      {"bref", (uint16_t)MODULE_CONST(Database, MagnetarFieldType, BLOB_REF),
       (uint16_t)MODULE_CONST(Database, MagnetarFieldFlag, PLAIN),
       (uint32_t)offsetof(AllTypesRecord, bref),
       (uint32_t)sizeof(MODULE_TYPE(Database, MagnetarBlobRef))},
  };
  const MODULE_TYPE(Database, MagnetarSchemaDesc) schema = {
      "AllTypes", 1U, (uint32_t)sizeof(AllTypesRecord), fields, 15U};
  uint16_t keyIdx = 99U;
  uint16_t idxCount = 99U;
  uint64_t hash1;
  uint64_t hash2;
  size_t recSize;
  AllTypesRecord inRec;
  AllTypesRecord outRec;
  unsigned char encoded[256];
  size_t encodedLen = 0U;

  assert(MODULE_FUNC(Database, MagnetarSchema, Validate)(&schema, &keyIdx,
                                                         &idxCount) ==
         STATUS_CONST(SUCCESS));
  assert(keyIdx == 8U);
  assert(idxCount == 3U);

  hash1 = MODULE_FUNC(Database, MagnetarSchema, ComputeHash)(&schema);
  hash2 = MODULE_FUNC(Database, MagnetarSchema, ComputeHash)(&schema);
  assert(hash1 != 0U && hash1 == hash2);

  recSize = MODULE_FUNC(Database, MagnetarSchema, RecordSize)(&schema);
  /* 1+1+1+2+2+4+4+8+8+4+8+16+4+16+16 = 95 bytes (no CPU padding). */
  assert(recSize == 95U);

  memset(&inRec, 0xCC, sizeof(inRec));
  inRec.b = true;
  inRec.i8 = -42;
  inRec.u8 = 200U;
  inRec.i16 = -1234;
  inRec.u16 = 54321U;
  inRec.i32 = -987654;
  inRec.u32 = 314159265U;
  inRec.i64 = -900000000000LL;
  inRec.u64 = UINT64_C(123456789012345);
  inRec.f32 = -3.5F;
  inRec.f64 = 2.718281828;
  memset(inRec.text, 0x77, sizeof(inRec.text));
  memcpy(inRec.text, "hello", 6U);
  inRec.raw[0] = 1U;
  inRec.raw[1] = 2U;
  inRec.raw[2] = 3U;
  inRec.raw[3] = 4U;
  inRec.tref.pageId = 7U;
  inRec.tref.length = 12U;
  inRec.tref.crc32c = 0x11223344U;
  inRec.bref.pageId = 9U;
  inRec.bref.length = 4096U;
  inRec.bref.crc32c = 0xAABBCCDDU;

  assert(MODULE_FUNC(Database, MagnetarSchema, EncodeRecord)(
             &schema, &inRec, encoded, sizeof(encoded), &encodedLen) ==
         STATUS_CONST(SUCCESS));
  assert(encodedLen == 95U);

  assert(MODULE_FUNC(Database, MagnetarSchema, DecodeRecord)(
             &schema, encoded, encodedLen, &outRec) ==
         STATUS_CONST(SUCCESS));
  assert(outRec.b == inRec.b);
  assert(outRec.i8 == inRec.i8);
  assert(outRec.u8 == inRec.u8);
  assert(outRec.i16 == inRec.i16);
  assert(outRec.u16 == inRec.u16);
  assert(outRec.i32 == inRec.i32);
  assert(outRec.u32 == inRec.u32);
  assert(outRec.i64 == inRec.i64);
  assert(outRec.u64 == inRec.u64);
  assert(outRec.f32 == inRec.f32);
  assert(outRec.f64 == inRec.f64);
  assert(strcmp(outRec.text, "hello") == 0);
  for (size_t i = 6U; i < 16U; ++i) {
    assert(outRec.text[i] == '\0');
  }
  assert(memcmp(outRec.raw, inRec.raw, 4U) == 0);
  assert(outRec.tref.pageId == 7U && outRec.tref.length == 12U &&
         outRec.tref.crc32c == 0x11223344U);
  assert(outRec.bref.pageId == 9U && outRec.bref.length == 4096U &&
         outRec.bref.crc32c == 0xAABBCCDDU);

  /* Negative validation cases */
  {
    MODULE_TYPE(Database, MagnetarFieldDesc) badNoKey[] = {
        {"x", (uint16_t)MODULE_CONST(Database, MagnetarFieldType, U64),
         (uint16_t)MODULE_CONST(Database, MagnetarFieldFlag, PLAIN), 0U, 8U}};
    MODULE_TYPE(Database, MagnetarSchemaDesc) badSchema = {"Bad", 1U, 8U,
                                                           badNoKey, 1U};
    assert(MODULE_FUNC(Database, MagnetarSchema, Validate)(&badSchema, NULL,
                                                           NULL) ==
           STATUS_CONST(INVALID_ARGUMENT));
  }
  {
    MODULE_TYPE(Database, MagnetarFieldDesc) badAutoI32[] = {
        {"id", (uint16_t)MODULE_CONST(Database, MagnetarFieldType, I32),
         (uint16_t)MODULE_CONST(Database, MagnetarFieldFlag, KEY) |
             (uint16_t)MODULE_CONST(Database, MagnetarFieldFlag, AUTO_ID),
         0U, 4U}};
    MODULE_TYPE(Database, MagnetarSchemaDesc) badSchema = {"Bad", 1U, 4U,
                                                           badAutoI32, 1U};
    assert(MODULE_FUNC(Database, MagnetarSchema, Validate)(&badSchema, NULL,
                                                           NULL) ==
           STATUS_CONST(INVALID_ARGUMENT));
  }
  {
    MODULE_TYPE(Database, MagnetarFieldDesc) badIdxBlob[] = {
        {"id", (uint16_t)MODULE_CONST(Database, MagnetarFieldType, U64),
         (uint16_t)MODULE_CONST(Database, MagnetarFieldFlag, KEY), 0U, 8U},
        {"b", (uint16_t)MODULE_CONST(Database, MagnetarFieldType, BLOB_REF),
         (uint16_t)MODULE_CONST(Database, MagnetarFieldFlag, INDEX), 8U,
         (uint32_t)sizeof(MODULE_TYPE(Database, MagnetarBlobRef))}};
    MODULE_TYPE(Database, MagnetarSchemaDesc) badSchema = {"Bad", 1U, 24U,
                                                           badIdxBlob, 2U};
    assert(MODULE_FUNC(Database, MagnetarSchema, Validate)(&badSchema, NULL,
                                                           NULL) ==
           STATUS_CONST(INVALID_ARGUMENT));
  }
}

static void TestOrderPreservingKeys(void) {
  int64_t i64Vals[] = {INT64_MIN, -1000000LL, -1LL, 0LL, 1LL, 1000000LL,
                       INT64_MAX};
  double f64Vals[] = {-1e100, -10.5, -0.001, -0.0, 0.0, 0.001, 10.5, 1e100};
  unsigned char prevKey[16];
  unsigned char curKey[16];
  size_t len = 0U;

  for (size_t i = 0U; i < sizeof(i64Vals) / sizeof(i64Vals[0]); ++i) {
    assert(MODULE_FUNC(Database, MagnetarSchema, EncodeOrderKey)(
               MODULE_CONST(Database, MagnetarFieldType, I64), &i64Vals[i], 8U,
               curKey, sizeof(curKey), &len) == STATUS_CONST(SUCCESS));
    assert(len == 8U);
    if (i > 0U) {
      assert(memcmp(prevKey, curKey, 8U) < 0);
    }
    memcpy(prevKey, curKey, 8U);
  }

  for (size_t i = 0U; i < sizeof(f64Vals) / sizeof(f64Vals[0]); ++i) {
    assert(MODULE_FUNC(Database, MagnetarSchema, EncodeOrderKey)(
               MODULE_CONST(Database, MagnetarFieldType, F64), &f64Vals[i], 8U,
               curKey, sizeof(curKey), &len) == STATUS_CONST(SUCCESS));
    assert(len == 8U);
    if (i > 0U) {
      if (f64Vals[i - 1U] == 0.0 && f64Vals[i] == 0.0) {
        assert(memcmp(prevKey, curKey, 8U) == 0);
      } else {
        assert(memcmp(prevKey, curKey, 8U) < 0);
      }
    }
    memcpy(prevKey, curKey, 8U);
  }

  {
    char a[16] = "alice\0garbage";
    char b[16] = "alice";
    char c[16] = "bob";
    unsigned char ka[16];
    unsigned char kb[16];
    unsigned char kc[16];
    assert(MODULE_FUNC(Database, MagnetarSchema, EncodeOrderKey)(
               MODULE_CONST(Database, MagnetarFieldType, FIXED_TEXT), a, 16U,
               ka, sizeof(ka), &len) == STATUS_CONST(SUCCESS));
    assert(MODULE_FUNC(Database, MagnetarSchema, EncodeOrderKey)(
               MODULE_CONST(Database, MagnetarFieldType, FIXED_TEXT), b, 16U,
               kb, sizeof(kb), &len) == STATUS_CONST(SUCCESS));
    assert(MODULE_FUNC(Database, MagnetarSchema, EncodeOrderKey)(
               MODULE_CONST(Database, MagnetarFieldType, FIXED_TEXT), c, 16U,
               kc, sizeof(kc), &len) == STATUS_CONST(SUCCESS));
    assert(memcmp(ka, kb, 16U) == 0);
    assert(memcmp(kb, kc, 16U) < 0);
  }
}

static void TestCatalogPersistence(void) {
  TrackingAllocContext allocCtx = {0};
  MODULE_TYPE(Database, MagnetarPager) pager = {0};
  MODULE_TYPE(Database, MagnetarPagerOptions) opts =
      MODULE_FUNC(Database, MagnetarPager, DefaultOptions)();
  MODULE_TYPE(Database, MagnetarMeta) meta = {0};
  MODULE_TYPE(Database, MagnetarTableCatalogEntry) entry = {0};
  MODULE_TYPE(Database, MagnetarTableCatalogEntry) loaded = {0};
  uint64_t catalogRoot = 0U;

  CleanupTestFile();
  opts.allocator = MakeTrackingAllocator(&allocCtx);
  assert(MODULE_FUNC(Database, MagnetarPager, Open)(&pager, kTestDbPath,
                                                    &opts) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarPager, BeginWrite)(&pager) ==
         STATUS_CONST(SUCCESS));

  entry.schemaVersion = 2U;
  entry.schemaHash = UINT64_C(0xDEADBEEFCAFEBABE);
  entry.dataRootPage = 42U;
  entry.nextAutoId = 101U;
  entry.rowCount = 100U;
  entry.fieldCount = 5U;
  entry.indexCount = 2U;
  entry.indexFieldIndices[0] = 1U;
  entry.indexRootPages[0] = 55U;
  entry.indexFieldIndices[1] = 3U;
  entry.indexRootPages[1] = 66U;

  assert(MODULE_FUNC(Database, MagnetarSchema, CatalogPut)(
             &pager, &catalogRoot, "Users", &entry) == STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarPager, SetCatalogRoot)(&pager,
                                                              catalogRoot) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarPager, CommitWrite)(&pager) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarPager, Close)(&pager) ==
         STATUS_CONST(SUCCESS));

  /* Reopen and read back from Catalog */
  assert(MODULE_FUNC(Database, MagnetarPager, Open)(&pager, kTestDbPath,
                                                    &opts) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarPager, GetMeta)(&pager, &meta) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarSchema, CatalogGet)(
             &pager, meta.catalogRootPage, "Users", &loaded) ==
         STATUS_CONST(SUCCESS));
  assert(loaded.schemaVersion == 2U);
  assert(loaded.schemaHash == UINT64_C(0xDEADBEEFCAFEBABE));
  assert(loaded.dataRootPage == 42U);
  assert(loaded.nextAutoId == 101U);
  assert(loaded.rowCount == 100U);
  assert(loaded.fieldCount == 5U);
  assert(loaded.indexCount == 2U);
  assert(loaded.indexFieldIndices[0] == 1U && loaded.indexRootPages[0] == 55U);
  assert(loaded.indexFieldIndices[1] == 3U && loaded.indexRootPages[1] == 66U);

  assert(MODULE_FUNC(Database, MagnetarPager, BeginWrite)(&pager) ==
         STATUS_CONST(SUCCESS));
  catalogRoot = meta.catalogRootPage;
  assert(MODULE_FUNC(Database, MagnetarSchema, CatalogRemove)(
             &pager, &catalogRoot, "Users") == STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarPager, SetCatalogRoot)(&pager,
                                                              catalogRoot) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarPager, CommitWrite)(&pager) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarSchema, CatalogGet)(
             &pager, catalogRoot, "Users", &loaded) ==
         STATUS_CONST(NOT_FOUND));

  assert(MODULE_FUNC(Database, MagnetarPager, Close)(&pager) ==
         STATUS_CONST(SUCCESS));
  assert(allocCtx.activeAllocs == 0U);
  assert(allocCtx.activeBytes == 0U);
  CleanupTestFile();
}

int main(void) {
  InitTestPaths();
  TestBlobArena();
  TestSchemaValidateAndRecordCodec();
  TestOrderPreservingKeys();
  TestCatalogPersistence();
  CleanupTestRoot();
  printf("MagnetarSchemaBlob tests passed!\n");
  return 0;
}
