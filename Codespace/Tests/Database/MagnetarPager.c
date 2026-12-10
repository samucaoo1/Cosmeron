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
  snprintf(leaf, sizeof(leaf), "cosmeron_magnetar_pager_%lu", pid);
  assert(MODULE_CALL(File, Path, Join,
                     (tmpDir, leaf, gTestRoot, sizeof(gTestRoot), &req)) ==
         STATUS_CONST(SUCCESS));
  (void)MODULE_CALL(File, Directory, RemoveAll, (gTestRoot));
  assert(MODULE_CALL(File, Directory, CreateAll, (gTestRoot)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(File, Path, Join,
                     (gTestRoot, "pager_test.mgtr", kTestDbPath,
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

static long GetFileLength(const char *path) {
  FILE *f = fopen(path, "rb");
  long len;
  assert(f != NULL);
  assert(fseek(f, 0, SEEK_END) == 0);
  len = ftell(f);
  assert(len >= 0);
  assert(fclose(f) == 0);
  return len;
}

static void TestCreateAndReopen(void) {
  TrackingAllocContext allocCtx = {0};
  MODULE_TYPE(Database, MagnetarPager) pager = {0};
  MODULE_TYPE(Database, MagnetarPagerOptions) opts =
      MODULE_FUNC(Database, MagnetarPager, DefaultOptions)();
  MODULE_TYPE(Database, MagnetarMeta) meta = {0};

  CleanupTestFile();
  opts.allocator = MakeTrackingAllocator(&allocCtx);

  assert(MODULE_FUNC(Database, MagnetarPager, Open)(&pager, kTestDbPath,
                                                    &opts) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarPager, IsOpen)(&pager));
  assert(MODULE_FUNC(Database, MagnetarPager, GetMeta)(&pager, &meta) ==
         STATUS_CONST(SUCCESS));
  assert(meta.formatVersion == 1U);
  assert(meta.pageSize == 4096U);
  assert(meta.txId == 0U);
  assert(meta.catalogRootPage == 0U);
  assert(meta.freeListRootPage == 0U);
  assert(meta.totalPages == 2U);
  assert(MODULE_FUNC(Database, MagnetarPager, Close)(&pager) ==
         STATUS_CONST(SUCCESS));
  assert(!MODULE_FUNC(Database, MagnetarPager, IsOpen)(&pager));
  assert(allocCtx.activeAllocs == 0U);
  assert(allocCtx.activeBytes == 0U);

  assert(GetFileLength(kTestDbPath) == 8192L);

  assert(MODULE_FUNC(Database, MagnetarPager, Open)(&pager, kTestDbPath,
                                                    &opts) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarPager, GetMeta)(&pager, &meta) ==
         STATUS_CONST(SUCCESS));
  assert(meta.txId == 0U);
  assert(meta.totalPages == 2U);
  assert(meta.catalogRootPage == 0U);
  assert(MODULE_FUNC(Database, MagnetarPager, Close)(&pager) ==
         STATUS_CONST(SUCCESS));
  assert(allocCtx.activeAllocs == 0U);
  assert(allocCtx.activeBytes == 0U);

  CleanupTestFile();
}

static void TestWriteCommitAndReopen(void) {
  TrackingAllocContext allocCtx = {0};
  MODULE_TYPE(Database, MagnetarPager) pager = {0};
  MODULE_TYPE(Database, MagnetarPagerOptions) opts =
      MODULE_FUNC(Database, MagnetarPager, DefaultOptions)();
  MODULE_TYPE(Database, MagnetarMeta) meta = {0};
  MODULE_TYPE(Database, MagnetarPageHeader) hdr = {0};
  unsigned char page[4096];
  unsigned char readBuf[4096];
  uint64_t pageId = 0U;

  CleanupTestFile();
  opts.allocator = MakeTrackingAllocator(&allocCtx);

  assert(MODULE_FUNC(Database, MagnetarPager, Open)(&pager, kTestDbPath,
                                                    &opts) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarPager, BeginWrite)(&pager) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarPager, AllocatePage)(
             &pager,
             MODULE_CONST(Database, MagnetarPageKind, CATALOG),
             &pageId, page) == STATUS_CONST(SUCCESS));
  assert(pageId == 2U);

  memset(page + 32, 0xAB, 128);
  assert(MODULE_FUNC(Database, MagnetarPager, WritePage)(
             &pager, pageId,
             MODULE_CONST(Database, MagnetarPageKind, CATALOG), 0U, 3U, 160U,
             page) == STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarPager, SetCatalogRoot)(&pager, pageId) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarPager, CommitWrite)(&pager) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarPager, Close)(&pager) ==
         STATUS_CONST(SUCCESS));

  assert(MODULE_FUNC(Database, MagnetarPager, Open)(&pager, kTestDbPath,
                                                    &opts) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarPager, GetMeta)(&pager, &meta) ==
         STATUS_CONST(SUCCESS));
  assert(meta.txId == 1U);
  assert(meta.catalogRootPage == 2U);
  assert(meta.totalPages == 3U);

  assert(MODULE_FUNC(Database, MagnetarPager, ReadPage)(&pager, 2U, readBuf,
                                                        &hdr) ==
         STATUS_CONST(SUCCESS));
  assert(hdr.pageId == 2U);
  assert(hdr.txId == 1U);
  assert(hdr.kind ==
         (uint16_t)MODULE_CONST(Database, MagnetarPageKind, CATALOG));
  assert(hdr.itemCount == 3U);
  assert(hdr.freeSpaceOffset == 160U);
  for (size_t i = 0U; i < 128U; ++i) {
    assert(readBuf[32U + i] == 0xABU);
  }
  assert(MODULE_FUNC(Database, MagnetarPager, Close)(&pager) ==
         STATUS_CONST(SUCCESS));
  assert(allocCtx.activeAllocs == 0U);
  assert(allocCtx.activeBytes == 0U);

  CleanupTestFile();
}

static void TestRollback(void) {
  TrackingAllocContext allocCtx = {0};
  MODULE_TYPE(Database, MagnetarPager) pager = {0};
  MODULE_TYPE(Database, MagnetarPagerOptions) opts =
      MODULE_FUNC(Database, MagnetarPager, DefaultOptions)();
  MODULE_TYPE(Database, MagnetarMeta) meta = {0};
  unsigned char page[4096];
  uint64_t pageId = 0U;

  CleanupTestFile();
  opts.allocator = MakeTrackingAllocator(&allocCtx);

  assert(MODULE_FUNC(Database, MagnetarPager, Open)(&pager, kTestDbPath,
                                                    &opts) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarPager, BeginWrite)(&pager) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarPager, AllocatePage)(
             &pager,
             MODULE_CONST(Database, MagnetarPageKind, BTREE_LEAF),
             &pageId, page) == STATUS_CONST(SUCCESS));
  assert(pageId == 2U);
  assert(MODULE_FUNC(Database, MagnetarPager, SetCatalogRoot)(&pager, 2U) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarPager, RollbackWrite)(&pager) ==
         STATUS_CONST(SUCCESS));

  assert(MODULE_FUNC(Database, MagnetarPager, GetMeta)(&pager, &meta) ==
         STATUS_CONST(SUCCESS));
  assert(meta.txId == 0U);
  assert(meta.catalogRootPage == 0U);
  assert(meta.totalPages == 2U);
  assert(MODULE_FUNC(Database, MagnetarPager, ReadPage)(&pager, 2U, page,
                                                        NULL) ==
         STATUS_CONST(OUT_OF_RANGE));
  assert(MODULE_FUNC(Database, MagnetarPager, Close)(&pager) ==
         STATUS_CONST(SUCCESS));
  assert(allocCtx.activeAllocs == 0U);
  assert(allocCtx.activeBytes == 0U);

  CleanupTestFile();
}

static void TestDualMetaCrashRecovery(void) {
  TrackingAllocContext allocCtx = {0};
  MODULE_TYPE(Database, MagnetarPager) pager = {0};
  MODULE_TYPE(Database, MagnetarPagerOptions) opts =
      MODULE_FUNC(Database, MagnetarPager, DefaultOptions)();
  MODULE_TYPE(Database, MagnetarMeta) meta = {0};
  unsigned char page[4096];
  uint64_t p1 = 0U;
  uint64_t p2 = 0U;

  CleanupTestFile();
  opts.allocator = MakeTrackingAllocator(&allocCtx);

  assert(MODULE_FUNC(Database, MagnetarPager, Open)(&pager, kTestDbPath,
                                                    &opts) ==
         STATUS_CONST(SUCCESS));

  /* txId = 1 -> written to Meta B (Page 1) */
  assert(MODULE_FUNC(Database, MagnetarPager, BeginWrite)(&pager) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarPager, AllocatePage)(
             &pager,
             MODULE_CONST(Database, MagnetarPageKind, CATALOG),
             &p1, page) == STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarPager, SetCatalogRoot)(&pager, p1) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarPager, CommitWrite)(&pager) ==
         STATUS_CONST(SUCCESS));

  /* txId = 2 -> written to Meta A (Page 0) */
  assert(MODULE_FUNC(Database, MagnetarPager, BeginWrite)(&pager) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarPager, AllocatePage)(
             &pager,
             MODULE_CONST(Database, MagnetarPageKind, CATALOG),
             &p2, page) == STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarPager, SetCatalogRoot)(&pager, p2) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarPager, CommitWrite)(&pager) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarPager, Close)(&pager) ==
         STATUS_CONST(SUCCESS));

  /* Simulate torn write on Meta A (Page 0): must recover cleanly to tx 1. */
  FlipByteInFile(kTestDbPath, 40L);
  assert(MODULE_FUNC(Database, MagnetarPager, Open)(&pager, kTestDbPath,
                                                    &opts) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarPager, GetMeta)(&pager, &meta) ==
         STATUS_CONST(SUCCESS));
  assert(meta.txId == 1U);
  assert(meta.catalogRootPage == p1);
  assert(MODULE_FUNC(Database, MagnetarPager, Close)(&pager) ==
         STATUS_CONST(SUCCESS));

  /* Corrupt Meta B (Page 1) too -> both invalid -> Open must fail. */
  FlipByteInFile(kTestDbPath, 4096L + 40L);
  assert(MODULE_FUNC(Database, MagnetarPager, Open)(&pager, kTestDbPath,
                                                    &opts) ==
         STATUS_CONST(INVALID_SEQUENCE));
  assert(!MODULE_FUNC(Database, MagnetarPager, IsOpen)(&pager));
  assert(allocCtx.activeAllocs == 0U);
  assert(allocCtx.activeBytes == 0U);

  CleanupTestFile();
}

static void TestDataPageCorruptionDetected(void) {
  TrackingAllocContext allocCtx = {0};
  MODULE_TYPE(Database, MagnetarPager) pager = {0};
  MODULE_TYPE(Database, MagnetarPagerOptions) opts =
      MODULE_FUNC(Database, MagnetarPager, DefaultOptions)();
  unsigned char page[4096];
  uint64_t pageId = 0U;

  CleanupTestFile();
  opts.allocator = MakeTrackingAllocator(&allocCtx);

  assert(MODULE_FUNC(Database, MagnetarPager, Open)(&pager, kTestDbPath,
                                                    &opts) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarPager, BeginWrite)(&pager) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarPager, AllocatePage)(
             &pager,
             MODULE_CONST(Database, MagnetarPageKind, BLOB_DATA),
             &pageId, page) == STATUS_CONST(SUCCESS));
  memset(page + 32, 0x55, 64);
  assert(MODULE_FUNC(Database, MagnetarPager, WritePage)(
             &pager, pageId,
             MODULE_CONST(Database, MagnetarPageKind, BLOB_DATA), 0U, 1U, 96U,
             page) == STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarPager, CommitWrite)(&pager) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarPager, Close)(&pager) ==
         STATUS_CONST(SUCCESS));

  FlipByteInFile(kTestDbPath, (long)(pageId * 4096U + 48U));
  assert(MODULE_FUNC(Database, MagnetarPager, Open)(&pager, kTestDbPath,
                                                    &opts) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarPager, ReadPage)(&pager, pageId, page,
                                                        NULL) ==
         STATUS_CONST(INVALID_SEQUENCE));
  assert(MODULE_FUNC(Database, MagnetarPager, Close)(&pager) ==
         STATUS_CONST(SUCCESS));
  assert(allocCtx.activeAllocs == 0U);
  assert(allocCtx.activeBytes == 0U);

  CleanupTestFile();
}

static void TestFreeListCowAndRecycling(void) {
  TrackingAllocContext allocCtx = {0};
  MODULE_TYPE(Database, MagnetarPager) pager = {0};
  MODULE_TYPE(Database, MagnetarPagerOptions) opts =
      MODULE_FUNC(Database, MagnetarPager, DefaultOptions)();
  MODULE_TYPE(Database, MagnetarPagerStats) stats = {0};
  unsigned char page[4096];
  uint64_t p1 = 0U;
  uint64_t p2 = 0U;
  uint64_t p3 = 0U;
  uint64_t r1 = 0U;
  uint64_t r2 = 0U;

  CleanupTestFile();
  opts.allocator = MakeTrackingAllocator(&allocCtx);

  assert(MODULE_FUNC(Database, MagnetarPager, Open)(&pager, kTestDbPath,
                                                    &opts) ==
         STATUS_CONST(SUCCESS));

  /* tx 1: allocate p1=2, p2=3 */
  assert(MODULE_FUNC(Database, MagnetarPager, BeginWrite)(&pager) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarPager, AllocatePage)(
             &pager,
             MODULE_CONST(Database, MagnetarPageKind, BTREE_LEAF),
             &p1, page) == STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarPager, AllocatePage)(
             &pager,
             MODULE_CONST(Database, MagnetarPageKind, BTREE_LEAF),
             &p2, page) == STATUS_CONST(SUCCESS));
  assert(p1 == 2U && p2 == 3U);
  assert(MODULE_FUNC(Database, MagnetarPager, CommitWrite)(&pager) ==
         STATUS_CONST(SUCCESS));

  /* tx 2: free p1 & p2, then allocate p3 in same tx -> must NOT reuse p1/p2 */
  assert(MODULE_FUNC(Database, MagnetarPager, BeginWrite)(&pager) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarPager, FreePage)(&pager, p1) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarPager, FreePage)(&pager, p2) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarPager, AllocatePage)(
             &pager,
             MODULE_CONST(Database, MagnetarPageKind, BTREE_LEAF),
             &p3, page) == STATUS_CONST(SUCCESS));
  assert(p3 == 4U);
  assert(MODULE_FUNC(Database, MagnetarPager, CommitWrite)(&pager) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarPager, Close)(&pager) ==
         STATUS_CONST(SUCCESS));

  /* Reopen: freelist must be restored from disk and recycle p1 & p2. */
  assert(MODULE_FUNC(Database, MagnetarPager, Open)(&pager, kTestDbPath,
                                                    &opts) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarPager, Stats)(&pager, &stats) ==
         STATUS_CONST(SUCCESS));
  assert(stats.freePageCount == 2U);

  assert(MODULE_FUNC(Database, MagnetarPager, BeginWrite)(&pager) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarPager, AllocatePage)(
             &pager,
             MODULE_CONST(Database, MagnetarPageKind, BTREE_LEAF),
             &r1, page) == STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarPager, AllocatePage)(
             &pager,
             MODULE_CONST(Database, MagnetarPageKind, BTREE_LEAF),
             &r2, page) == STATUS_CONST(SUCCESS));
  assert((r1 == p1 && r2 == p2) || (r1 == p2 && r2 == p1));
  assert(MODULE_FUNC(Database, MagnetarPager, CommitWrite)(&pager) ==
         STATUS_CONST(SUCCESS));

  assert(MODULE_FUNC(Database, MagnetarPager, Stats)(&pager, &stats) ==
         STATUS_CONST(SUCCESS));
  /* The CoW freelist page from tx 2 is now in the free list for future txs. */
  assert(stats.freePageCount == 1U);
  assert(MODULE_FUNC(Database, MagnetarPager, Close)(&pager) ==
         STATUS_CONST(SUCCESS));
  assert(allocCtx.activeAllocs == 0U);
  assert(allocCtx.activeBytes == 0U);

  CleanupTestFile();
}

static void TestLruCacheEviction(void) {
  TrackingAllocContext allocCtx = {0};
  MODULE_TYPE(Database, MagnetarPager) pager = {0};
  MODULE_TYPE(Database, MagnetarPagerOptions) opts =
      MODULE_FUNC(Database, MagnetarPager, DefaultOptions)();
  MODULE_TYPE(Database, MagnetarPagerStats) stats = {0};
  unsigned char page[4096];
  uint64_t ids[16];

  CleanupTestFile();
  opts.allocator = MakeTrackingAllocator(&allocCtx);
  opts.cacheCapacity = 4U;

  assert(MODULE_FUNC(Database, MagnetarPager, Open)(&pager, kTestDbPath,
                                                    &opts) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarPager, BeginWrite)(&pager) ==
         STATUS_CONST(SUCCESS));
  for (size_t i = 0U; i < 16U; ++i) {
    assert(MODULE_FUNC(Database, MagnetarPager, AllocatePage)(
               &pager,
               MODULE_CONST(Database, MagnetarPageKind, BLOB_DATA),
               &ids[i], page) == STATUS_CONST(SUCCESS));
    memset(page + 32, (int)(0x10U + i), 64);
    assert(MODULE_FUNC(Database, MagnetarPager, WritePage)(
               &pager, ids[i],
               MODULE_CONST(Database, MagnetarPageKind, BLOB_DATA), 0U, 1U, 96U,
               page) == STATUS_CONST(SUCCESS));
  }
  assert(MODULE_FUNC(Database, MagnetarPager, CommitWrite)(&pager) ==
         STATUS_CONST(SUCCESS));

  for (size_t i = 0U; i < 16U; ++i) {
    assert(MODULE_FUNC(Database, MagnetarPager, ReadPage)(&pager, ids[i], page,
                                                          NULL) ==
           STATUS_CONST(SUCCESS));
    assert(page[32] == (unsigned char)(0x10U + i));
  }
  for (size_t i = 12U; i < 16U; ++i) {
    assert(MODULE_FUNC(Database, MagnetarPager, ReadPage)(&pager, ids[i], page,
                                                          NULL) ==
           STATUS_CONST(SUCCESS));
    assert(page[32] == (unsigned char)(0x10U + i));
  }

  assert(MODULE_FUNC(Database, MagnetarPager, Stats)(&pager, &stats) ==
         STATUS_CONST(SUCCESS));
  assert(stats.cachedPages == 4U);
  assert(stats.cacheHits >= 4U);

  assert(MODULE_FUNC(Database, MagnetarPager, Close)(&pager) ==
         STATUS_CONST(SUCCESS));
  assert(allocCtx.activeAllocs == 0U);
  assert(allocCtx.activeBytes == 0U);

  CleanupTestFile();
}

int main(void) {
  InitTestPaths();
  TestCreateAndReopen();
  TestWriteCommitAndReopen();
  TestRollback();
  TestDualMetaCrashRecovery();
  TestDataPageCorruptionDetected();
  TestFreeListCowAndRecycling();
  TestLruCacheEviction();
  CleanupTestRoot();
  printf("MagnetarPager tests passed!\n");
  return 0;
}
