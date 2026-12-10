#include "../../Cosmeron/Modules/Database/Database.h"
#include "../../Cosmeron/Modules/File/File.h"

#include <assert.h>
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
  snprintf(leaf, sizeof(leaf), "cosmeron_magnetar_btree_%lu", pid);
  assert(MODULE_CALL(File, Path, Join,
                     (tmpDir, leaf, gTestRoot, sizeof(gTestRoot), &req)) ==
         STATUS_CONST(SUCCESS));
  (void)MODULE_CALL(File, Directory, RemoveAll, (gTestRoot));
  assert(MODULE_CALL(File, Directory, CreateAll, (gTestRoot)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(File, Path, Join,
                     (gTestRoot, "btree_test.mgtr", kTestDbPath,
                      sizeof(kTestDbPath), &req)) == STATUS_CONST(SUCCESS));
}

static void CleanupTestRoot(void) {
  (void)MODULE_CALL(File, Directory, RemoveAll, (gTestRoot));
}

static void CleanupTestFile(void) { (void)remove(kTestDbPath); }

static void EncodeBE64(uint64_t val, unsigned char out[8]) {
  for (size_t i = 0U; i < 8U; ++i) {
    out[7U - i] = (unsigned char)((val >> (i * 8U)) & 0xFFU);
  }
}

static uint64_t DecodeBE64(const unsigned char in[8]) {
  uint64_t val = 0U;
  for (size_t i = 0U; i < 8U; ++i) {
    val = (val << 8U) | (uint64_t)in[i];
  }
  return val;
}

static void TestEmptyTree(void) {
  TrackingAllocContext allocCtx = {0};
  MODULE_TYPE(Database, MagnetarPager) pager = {0};
  MODULE_TYPE(Database, MagnetarPagerOptions) opts =
      MODULE_FUNC(Database, MagnetarPager, DefaultOptions)();
  MODULE_TYPE(Database, MagnetarCursor) cursor;
  unsigned char key[8] = {0, 0, 0, 0, 0, 0, 0, 1};
  unsigned char val[16];
  size_t valLen = 0U;
  uint64_t count = 99U;
  bool exists = true;

  CleanupTestFile();
  opts.allocator = MakeTrackingAllocator(&allocCtx);
  assert(MODULE_FUNC(Database, MagnetarPager, Open)(&pager, kTestDbPath,
                                                    &opts) ==
         STATUS_CONST(SUCCESS));

  assert(MODULE_FUNC(Database, MagnetarBTree, Get)(&pager, 0U, key, 8U, val,
                                                   sizeof(val), &valLen) ==
         STATUS_CONST(NOT_FOUND));
  assert(MODULE_FUNC(Database, MagnetarBTree, Exists)(&pager, 0U, key, 8U,
                                                      &exists) ==
         STATUS_CONST(SUCCESS));
  assert(!exists);
  assert(MODULE_FUNC(Database, MagnetarBTree, Count)(&pager, 0U, &count) ==
         STATUS_CONST(SUCCESS));
  assert(count == 0U);

  MODULE_FUNC(Database, MagnetarCursor, Init)(&cursor, &pager, 0U);
  assert(MODULE_FUNC(Database, MagnetarCursor, SeekFirst)(&cursor) ==
         STATUS_CONST(SUCCESS));
  assert(!MODULE_FUNC(Database, MagnetarCursor, IsValid)(&cursor));
  assert(MODULE_FUNC(Database, MagnetarCursor, SeekLast)(&cursor) ==
         STATUS_CONST(SUCCESS));
  assert(!MODULE_FUNC(Database, MagnetarCursor, IsValid)(&cursor));
  assert(MODULE_FUNC(Database, MagnetarCursor, SeekGte)(&cursor, key, 8U) ==
         STATUS_CONST(SUCCESS));
  assert(!MODULE_FUNC(Database, MagnetarCursor, IsValid)(&cursor));

  assert(MODULE_FUNC(Database, MagnetarPager, BeginWrite)(&pager) ==
         STATUS_CONST(SUCCESS));
  {
    uint64_t root = 0U;
    assert(MODULE_FUNC(Database, MagnetarBTree, Remove)(&pager, &root, false,
                                                        key, 8U) ==
           STATUS_CONST(NOT_FOUND));
  }
  assert(MODULE_FUNC(Database, MagnetarPager, RollbackWrite)(&pager) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarPager, Close)(&pager) ==
         STATUS_CONST(SUCCESS));
  assert(allocCtx.activeAllocs == 0U);
  assert(allocCtx.activeBytes == 0U);
  CleanupTestFile();
}

static void TestSingleLeafCrudAndInsufficientSpace(void) {
  TrackingAllocContext allocCtx = {0};
  MODULE_TYPE(Database, MagnetarPager) pager = {0};
  MODULE_TYPE(Database, MagnetarPagerOptions) opts =
      MODULE_FUNC(Database, MagnetarPager, DefaultOptions)();
  MODULE_TYPE(Database, MagnetarCursor) cursor;
  uint64_t root = 0U;
  char buf[32];
  size_t len = 0U;
  bool exists = false;

  CleanupTestFile();
  opts.allocator = MakeTrackingAllocator(&allocCtx);
  assert(MODULE_FUNC(Database, MagnetarPager, Open)(&pager, kTestDbPath,
                                                    &opts) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarPager, BeginWrite)(&pager) ==
         STATUS_CONST(SUCCESS));

  assert(MODULE_FUNC(Database, MagnetarBTree, Insert)(
             &pager, &root, false, "alpha", 5U, "one", 3U) ==
         STATUS_CONST(SUCCESS));
  assert(root != 0U);
  assert(MODULE_FUNC(Database, MagnetarBTree, Insert)(
             &pager, &root, false, "alpha", 5U, "dup", 3U) ==
         STATUS_CONST(ALREADY_EXISTS));
  assert(MODULE_FUNC(Database, MagnetarBTree, Upsert)(
             &pager, &root, false, "alpha", 5U, "updated-one", 11U) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarBTree, Exists)(&pager, root, "alpha", 5U,
                                                      &exists) ==
         STATUS_CONST(SUCCESS));
  assert(exists);

  /* Check INSUFFICIENT_SPACE on Get */
  assert(MODULE_FUNC(Database, MagnetarBTree, Get)(&pager, root, "alpha", 5U,
                                                   buf, 4U, &len) ==
         STATUS_CONST(INSUFFICIENT_SPACE));
  assert(len == 11U);
  assert(MODULE_FUNC(Database, MagnetarBTree, Get)(&pager, root, "alpha", 5U,
                                                   buf, sizeof(buf), &len) ==
         STATUS_CONST(SUCCESS));
  assert(len == 11U);
  assert(memcmp(buf, "updated-one", 11U) == 0);

  /* Check INSUFFICIENT_SPACE on Cursor Current */
  MODULE_FUNC(Database, MagnetarCursor, Init)(&cursor, &pager, root);
  assert(MODULE_FUNC(Database, MagnetarCursor, SeekFirst)(&cursor) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarCursor, IsValid)(&cursor));
  {
    size_t kLen = 0U;
    size_t vLen = 0U;
    assert(MODULE_FUNC(Database, MagnetarCursor, Current)(
               &cursor, buf, 2U, &kLen, NULL, 0U, &vLen) ==
           STATUS_CONST(INSUFFICIENT_SPACE));
    assert(kLen == 5U);
    assert(vLen == 11U);
  }

  assert(MODULE_FUNC(Database, MagnetarBTree, Remove)(&pager, &root, false,
                                                      "alpha", 5U) ==
         STATUS_CONST(SUCCESS));
  assert(root == 0U);
  assert(MODULE_FUNC(Database, MagnetarPager, CommitWrite)(&pager) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarPager, Close)(&pager) ==
         STATUS_CONST(SUCCESS));
  assert(allocCtx.activeAllocs == 0U);
  assert(allocCtx.activeBytes == 0U);
  CleanupTestFile();
}

static void TestMultiLevelSplitsCursorsAndDeletions(void) {
  TrackingAllocContext allocCtx = {0};
  MODULE_TYPE(Database, MagnetarPager) pager = {0};
  MODULE_TYPE(Database, MagnetarPagerOptions) opts =
      MODULE_FUNC(Database, MagnetarPager, DefaultOptions)();
  MODULE_TYPE(Database, MagnetarMeta) meta = {0};
  MODULE_TYPE(Database, MagnetarCursor) cursor;
  uint64_t root = 0U;
  uint64_t count = 0U;
  const uint64_t N = 1000U;

  CleanupTestFile();
  opts.allocator = MakeTrackingAllocator(&allocCtx);
  assert(MODULE_FUNC(Database, MagnetarPager, Open)(&pager, kTestDbPath,
                                                    &opts) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarPager, BeginWrite)(&pager) ==
         STATUS_CONST(SUCCESS));

  /* Insert 1000 keys in scrambled order (stride coprime to 1000: 373). */
  for (uint64_t i = 0U; i < N; ++i) {
    uint64_t k = (i * 373U) % N;
    unsigned char keyBuf[8];
    unsigned char valBuf[64];
    size_t valLen = 16U + (size_t)(k % 40U);
    EncodeBE64(k, keyBuf);
    memset(valBuf, (int)(k & 0xFFU), valLen);
    assert(MODULE_FUNC(Database, MagnetarBTree, Insert)(
               &pager, &root, false, keyBuf, 8U, valBuf, valLen) ==
           STATUS_CONST(SUCCESS));
  }
  assert(MODULE_FUNC(Database, MagnetarPager, SetCatalogRoot)(&pager, root) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarPager, CommitWrite)(&pager) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarPager, Close)(&pager) ==
         STATUS_CONST(SUCCESS));

  /* Reopen and verify all 1000 keys via Get & Count. */
  assert(MODULE_FUNC(Database, MagnetarPager, Open)(&pager, kTestDbPath,
                                                    &opts) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarPager, GetMeta)(&pager, &meta) ==
         STATUS_CONST(SUCCESS));
  root = meta.catalogRootPage;
  assert(MODULE_FUNC(Database, MagnetarBTree, Count)(&pager, root, &count) ==
         STATUS_CONST(SUCCESS));
  assert(count == N);

  for (uint64_t k = 0U; k < N; ++k) {
    unsigned char keyBuf[8];
    unsigned char valBuf[64];
    size_t valLen = 0U;
    size_t expectedLen = 16U + (size_t)(k % 40U);
    EncodeBE64(k, keyBuf);
    assert(MODULE_FUNC(Database, MagnetarBTree, Get)(
               &pager, root, keyBuf, 8U, valBuf, sizeof(valBuf), &valLen) ==
           STATUS_CONST(SUCCESS));
    assert(valLen == expectedLen);
    for (size_t j = 0U; j < valLen; ++j) {
      assert(valBuf[j] == (unsigned char)(k & 0xFFU));
    }
  }

  /* Forward cursor scan: 0 .. 999 */
  MODULE_FUNC(Database, MagnetarCursor, Init)(&cursor, &pager, root);
  assert(MODULE_FUNC(Database, MagnetarCursor, SeekFirst)(&cursor) ==
         STATUS_CONST(SUCCESS));
  for (uint64_t expected = 0U; expected < N; ++expected) {
    unsigned char kOut[8];
    size_t kLen = 0U;
    assert(MODULE_FUNC(Database, MagnetarCursor, IsValid)(&cursor));
    assert(MODULE_FUNC(Database, MagnetarCursor, Current)(
               &cursor, kOut, sizeof(kOut), &kLen, NULL, 0U, NULL) ==
           STATUS_CONST(SUCCESS));
    assert(kLen == 8U);
    assert(DecodeBE64(kOut) == expected);
    assert(MODULE_FUNC(Database, MagnetarCursor, Next)(&cursor) ==
           STATUS_CONST(SUCCESS));
  }
  assert(!MODULE_FUNC(Database, MagnetarCursor, IsValid)(&cursor));

  /* Backward cursor scan: 999 .. 0 */
  assert(MODULE_FUNC(Database, MagnetarCursor, SeekLast)(&cursor) ==
         STATUS_CONST(SUCCESS));
  for (uint64_t idx = 0U; idx < N; ++idx) {
    uint64_t expected = N - 1U - idx;
    unsigned char kOut[8];
    size_t kLen = 0U;
    assert(MODULE_FUNC(Database, MagnetarCursor, IsValid)(&cursor));
    assert(MODULE_FUNC(Database, MagnetarCursor, Current)(
               &cursor, kOut, sizeof(kOut), &kLen, NULL, 0U, NULL) ==
           STATUS_CONST(SUCCESS));
    assert(kLen == 8U);
    assert(DecodeBE64(kOut) == expected);
    assert(MODULE_FUNC(Database, MagnetarCursor, Prev)(&cursor) ==
           STATUS_CONST(SUCCESS));
  }
  assert(!MODULE_FUNC(Database, MagnetarCursor, IsValid)(&cursor));

  /* Delete 700 keys (0..699) in committed tx */
  assert(MODULE_FUNC(Database, MagnetarPager, BeginWrite)(&pager) ==
         STATUS_CONST(SUCCESS));
  for (uint64_t k = 0U; k < 700U; ++k) {
    unsigned char keyBuf[8];
    EncodeBE64(k, keyBuf);
    assert(MODULE_FUNC(Database, MagnetarBTree, Remove)(&pager, &root, false,
                                                        keyBuf, 8U) ==
           STATUS_CONST(SUCCESS));
  }
  assert(MODULE_FUNC(Database, MagnetarPager, SetCatalogRoot)(&pager, root) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarPager, CommitWrite)(&pager) ==
         STATUS_CONST(SUCCESS));

  assert(MODULE_FUNC(Database, MagnetarBTree, Count)(&pager, root, &count) ==
         STATUS_CONST(SUCCESS));
  assert(count == 300U);

  /* SeekGte: exact hit, between-keys hit, and past-end EOF */
  MODULE_FUNC(Database, MagnetarCursor, Init)(&cursor, &pager, root);
  {
    unsigned char target[8];
    unsigned char kOut[8];
    size_t kLen = 0U;

    EncodeBE64(500U, target);
    assert(MODULE_FUNC(Database, MagnetarCursor, SeekGte)(&cursor, target,
                                                          8U) ==
           STATUS_CONST(SUCCESS));
    assert(MODULE_FUNC(Database, MagnetarCursor, IsValid)(&cursor));
    assert(MODULE_FUNC(Database, MagnetarCursor, Current)(
               &cursor, kOut, sizeof(kOut), &kLen, NULL, 0U, NULL) ==
           STATUS_CONST(SUCCESS));
    assert(DecodeBE64(kOut) == 700U);

    EncodeBE64(850U, target);
    assert(MODULE_FUNC(Database, MagnetarCursor, SeekGte)(&cursor, target,
                                                          8U) ==
           STATUS_CONST(SUCCESS));
    assert(MODULE_FUNC(Database, MagnetarCursor, IsValid)(&cursor));
    assert(MODULE_FUNC(Database, MagnetarCursor, Current)(
               &cursor, kOut, sizeof(kOut), &kLen, NULL, 0U, NULL) ==
           STATUS_CONST(SUCCESS));
    assert(DecodeBE64(kOut) == 850U);

    EncodeBE64(1500U, target);
    assert(MODULE_FUNC(Database, MagnetarCursor, SeekGte)(&cursor, target,
                                                          8U) ==
           STATUS_CONST(SUCCESS));
    assert(!MODULE_FUNC(Database, MagnetarCursor, IsValid)(&cursor));
  }

  /* Rollback deletion of 100 keys -> count must remain 300 */
  assert(MODULE_FUNC(Database, MagnetarPager, BeginWrite)(&pager) ==
         STATUS_CONST(SUCCESS));
  {
    uint64_t txRoot = root;
    for (uint64_t k = 700U; k < 800U; ++k) {
      unsigned char keyBuf[8];
      EncodeBE64(k, keyBuf);
      assert(MODULE_FUNC(Database, MagnetarBTree, Remove)(&pager, &txRoot,
                                                          false, keyBuf, 8U) ==
             STATUS_CONST(SUCCESS));
    }
    assert(MODULE_FUNC(Database, MagnetarPager, RollbackWrite)(&pager) ==
           STATUS_CONST(SUCCESS));
  }
  assert(MODULE_FUNC(Database, MagnetarBTree, Count)(&pager, root, &count) ==
         STATUS_CONST(SUCCESS));
  assert(count == 300U);

  /* Delete remaining 300 keys -> root must collapse to 0 */
  assert(MODULE_FUNC(Database, MagnetarPager, BeginWrite)(&pager) ==
         STATUS_CONST(SUCCESS));
  for (uint64_t k = 700U; k < N; ++k) {
    unsigned char keyBuf[8];
    EncodeBE64(k, keyBuf);
    assert(MODULE_FUNC(Database, MagnetarBTree, Remove)(&pager, &root, false,
                                                        keyBuf, 8U) ==
           STATUS_CONST(SUCCESS));
  }
  assert(root == 0U);
  assert(MODULE_FUNC(Database, MagnetarPager, SetCatalogRoot)(&pager, root) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarPager, CommitWrite)(&pager) ==
         STATUS_CONST(SUCCESS));

  assert(MODULE_FUNC(Database, MagnetarBTree, Count)(&pager, root, &count) ==
         STATUS_CONST(SUCCESS));
  assert(count == 0U);

  assert(MODULE_FUNC(Database, MagnetarPager, Close)(&pager) ==
         STATUS_CONST(SUCCESS));
  assert(allocCtx.activeAllocs == 0U);
  assert(allocCtx.activeBytes == 0U);
  CleanupTestFile();
}

int main(void) {
  InitTestPaths();
  TestEmptyTree();
  TestSingleLeafCrudAndInsufficientSpace();
  TestMultiLevelSplitsCursorsAndDeletions();
  CleanupTestRoot();
  printf("MagnetarBTree tests passed!\n");
  return 0;
}
