#include "../../Cosmeron/Modules/Database/Database.h"
#include "../../Cosmeron/Modules/Database/Magnetar/Model.def"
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

/* Single X-Macro Model Definitions */
#define PRODUCT_FIELDS(X)                                                      \
  X((id, U64, 0, KEY | AUTO_ID))                                               \
  X((sku, FIXED_TEXT, 32, UNIQUE))                                             \
  X((name, FIXED_TEXT, 64, INDEX))                                             \
  X((price, F64, 0, INDEX))                                                    \
  X((notes, TEXT_REF, 0, PLAIN))

MAGNETAR_DEFINE_MODEL(Product, "Products", 1, uint64_t, PRODUCT_FIELDS);

#define TAG_FIELDS(X)                                                          \
  X((id, U64, 0, KEY | AUTO_ID))                                               \
  X((label, FIXED_TEXT, 32, UNIQUE))

MAGNETAR_DEFINE_MODEL(Tag, "Tags", 1, uint64_t, TAG_FIELDS);

static char gTestRoot[512];
static char kMainDbPath[512];
static char kBackupDbPath[512];
static char kCompactDbPath[512];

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
  snprintf(leaf, sizeof(leaf), "cosmeron_magnetar_prod_%lu", pid);
  assert(MODULE_CALL(File, Path, Join,
                     (tmpDir, leaf, gTestRoot, sizeof(gTestRoot), &req)) ==
         STATUS_CONST(SUCCESS));
  (void)MODULE_CALL(File, Directory, RemoveAll, (gTestRoot));
  assert(MODULE_CALL(File, Directory, CreateAll, (gTestRoot)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(File, Path, Join,
                     (gTestRoot, "prod_main.mgtr", kMainDbPath,
                      sizeof(kMainDbPath), &req)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(File, Path, Join,
                     (gTestRoot, "prod_backup.mgtr", kBackupDbPath,
                      sizeof(kBackupDbPath), &req)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(File, Path, Join,
                     (gTestRoot, "prod_compact.mgtr", kCompactDbPath,
                      sizeof(kCompactDbPath), &req)) == STATUS_CONST(SUCCESS));
}

static void CleanupTestRoot(void) {
  (void)MODULE_CALL(File, Directory, RemoveAll, (gTestRoot));
}

static void CleanupFiles(void) {
  (void)remove(kMainDbPath);
  (void)remove(kBackupDbPath);
  (void)remove(kCompactDbPath);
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

static void TestModelListDropVerifyAndBackup(void) {
  TrackingAllocContext allocCtx = {0};
  MODULE_TYPE(Database, MagnetarPagerOptions) opts =
      MODULE_FUNC(Database, MagnetarEngine, DefaultOptions)();
  MODULE_TYPE(Database, MagnetarEngine) engine = {0};
  MODULE_TYPE(Database, MagnetarTransaction) tx = {0};
  MODULE_TYPED(Database, MagnetarTable, Product) products = {0};
  MODULE_TYPED(Database, MagnetarTable, Tag) tags = {0};
  MODULE_TYPED(Database, MagnetarQuery, Product) q = {0};
  char tableNames[4][64];
  size_t tableCount = 0U;
  uint64_t checkedPages = 0U;
  TProduct p1 = {0};
  TProduct pOut = {0};
  char notesOut[128];

  CleanupFiles();
  opts.allocator = MakeTrackingAllocator(&allocCtx);

  assert(MODULE_FUNC(Database, MagnetarEngine, Open)(&engine, kMainDbPath,
                                                     &opts) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarTransaction, Begin)(
             &tx, &engine, MODULE_CONST(Database, MagnetarTxMode, READ_WRITE)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarTable, Product, Attach)(
             &products, &tx, Product_Schema()) == STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarTable, Tag, Attach)(
             &tags, &tx, Tag_Schema()) == STATUS_CONST(SUCCESS));

  snprintf(p1.sku, sizeof(p1.sku), "SKU-001");
  snprintf(p1.name, sizeof(p1.name), "Quantum Drive");
  p1.price = 199.95;
  assert(MODULE_FUNC(Database, MagnetarTransaction, WriteText)(
             &tx, "High-density CoW drive", &p1.notes) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarTable, Product, Insert)(&products, &tx,
                                                               &p1) ==
         STATUS_CONST(SUCCESS));
  assert(p1.id == 1U);

  {
    TTag t1 = {0};
    snprintf(t1.label, sizeof(t1.label), "hardware");
    assert(MODULE_FUNC(Database, MagnetarTable, Tag, Insert)(&tags, &tx, &t1) ==
           STATUS_CONST(SUCCESS));
  }

  assert(MODULE_FUNC(Database, MagnetarTable, ListTables)(
             &tx, (char *)tableNames, 4U, 64U, &tableCount) ==
         STATUS_CONST(SUCCESS));
  assert(tableCount == 2U);
  assert(strcmp(tableNames[0], "Products") == 0);
  assert(strcmp(tableNames[1], "Tags") == 0);

  /* Drop Tags table */
  assert(MODULE_FUNC(Database, MagnetarTable, Drop)(&tx, "Tags") ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarTable, ListTables)(
             &tx, (char *)tableNames, 4U, 64U, &tableCount) ==
         STATUS_CONST(SUCCESS));
  assert(tableCount == 1U);
  assert(strcmp(tableNames[0], "Products") == 0);

  assert(MODULE_FUNC(Database, MagnetarTransaction, Commit)(&tx) ==
         STATUS_CONST(SUCCESS));

  /* Verify integrity */
  assert(MODULE_FUNC(Database, MagnetarEngine, Verify)(&engine,
                                                       &checkedPages) ==
         STATUS_CONST(SUCCESS));
  assert(checkedPages >= 5U);

  /* BackupTo preserves everything including TextRef blobs */
  assert(MODULE_FUNC(Database, MagnetarEngine, BackupTo)(&engine,
                                                         kBackupDbPath) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarEngine, Close)(&engine) ==
         STATUS_CONST(SUCCESS));

  assert(MODULE_FUNC(Database, MagnetarEngine, Open)(&engine, kBackupDbPath,
                                                     &opts) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarEngine, Verify)(&engine,
                                                       &checkedPages) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarTransaction, Begin)(
             &tx, &engine, MODULE_CONST(Database, MagnetarTxMode, READ_ONLY)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarTable, Product, Attach)(
             &products, &tx, Product_Schema()) == STATUS_CONST(SUCCESS));

  {
    double minPrice = 100.0;
    double maxPrice = 300.0;
    MODULE_FUNC(Database, MagnetarQuery, Product, Prepare)(&q, &products.base,
                                                           &tx);
    assert(MODULE_FUNC(Database, MagnetarQuery, Product, First)(
               MODULE_FUNC(Database, MagnetarQuery, Product, FilterRange)(
                   &q, MAGNETAR_FIELD(Product, price), &minPrice, &maxPrice),
               &pOut) == STATUS_CONST(SUCCESS));
    assert(pOut.id == 1U && strcmp(pOut.sku, "SKU-001") == 0);
    assert(MODULE_FUNC(Database, MagnetarTransaction, ReadText)(
               &tx, pOut.notes, notesOut, sizeof(notesOut), NULL) ==
           STATUS_CONST(SUCCESS));
    assert(strcmp(notesOut, "High-density CoW drive") == 0);
  }

  assert(MODULE_FUNC(Database, MagnetarTransaction, Commit)(&tx) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarEngine, Close)(&engine) ==
         STATUS_CONST(SUCCESS));

  /* Corrupt a data page in backup and confirm Verify detects it */
  FlipByteInFile(kBackupDbPath, (long)(pOut.notes.pageId * 4096U + 64U));
  assert(MODULE_FUNC(Database, MagnetarEngine, Open)(&engine, kBackupDbPath,
                                                     &opts) ==
         STATUS_CONST(SUCCESS));
  /* Verify checks B+Tree + FreeList; Blob Read checks blob CRC32C */
  assert(MODULE_FUNC(Database, MagnetarTransaction, Begin)(
             &tx, &engine, MODULE_CONST(Database, MagnetarTxMode, READ_ONLY)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarTransaction, ReadText)(
             &tx, pOut.notes, notesOut, sizeof(notesOut), NULL) ==
         STATUS_CONST(INVALID_SEQUENCE));
  assert(MODULE_FUNC(Database, MagnetarTransaction, Commit)(&tx) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarEngine, Close)(&engine) ==
         STATUS_CONST(SUCCESS));

  assert(allocCtx.activeAllocs == 0U);
  assert(allocCtx.activeBytes == 0U);
  CleanupFiles();
}

static void TestCompactTo(void) {
  TrackingAllocContext allocCtx = {0};
  MODULE_TYPE(Database, MagnetarPagerOptions) opts =
      MODULE_FUNC(Database, MagnetarEngine, DefaultOptions)();
  MODULE_TYPE(Database, MagnetarEngine) engine = {0};
  MODULE_TYPE(Database, MagnetarTransaction) tx = {0};
  MODULE_TYPED(Database, MagnetarTable, Tag) tags = {0};
  long origSize;
  long compactSize;
  uint64_t count = 0U;

  CleanupFiles();
  opts.allocator = MakeTrackingAllocator(&allocCtx);

  assert(MODULE_FUNC(Database, MagnetarEngine, Open)(&engine, kMainDbPath,
                                                     &opts) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarTransaction, Begin)(
             &tx, &engine, MODULE_CONST(Database, MagnetarTxMode, READ_WRITE)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarTable, Tag, Attach)(
             &tags, &tx, Tag_Schema()) == STATUS_CONST(SUCCESS));
  for (uint64_t i = 1U; i <= 200U; ++i) {
    TTag t = {0};
    snprintf(t.label, sizeof(t.label), "tag-%04llu",
             (unsigned long long)i);
    assert(MODULE_FUNC(Database, MagnetarTable, Tag, Insert)(&tags, &tx, &t) ==
           STATUS_CONST(SUCCESS));
  }
  assert(MODULE_FUNC(Database, MagnetarTransaction, Commit)(&tx) ==
         STATUS_CONST(SUCCESS));

  /* Delete 180 tags */
  assert(MODULE_FUNC(Database, MagnetarTransaction, Begin)(
             &tx, &engine, MODULE_CONST(Database, MagnetarTxMode, READ_WRITE)) ==
         STATUS_CONST(SUCCESS));
  for (uint64_t i = 1U; i <= 180U; ++i) {
    assert(MODULE_FUNC(Database, MagnetarTable, Tag, Remove)(&tags, &tx, i) ==
           STATUS_CONST(SUCCESS));
  }
  assert(MODULE_FUNC(Database, MagnetarTransaction, Commit)(&tx) ==
         STATUS_CONST(SUCCESS));

  assert(MODULE_FUNC(Database, MagnetarEngine, CompactTo)(&engine,
                                                          kCompactDbPath) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarEngine, Close)(&engine) ==
         STATUS_CONST(SUCCESS));

  origSize = GetFileLength(kMainDbPath);
  compactSize = GetFileLength(kCompactDbPath);
  assert(compactSize < origSize);

  /* Verify compacted DB */
  assert(MODULE_FUNC(Database, MagnetarEngine, Open)(&engine, kCompactDbPath,
                                                     &opts) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarEngine, Verify)(&engine, NULL) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarTransaction, Begin)(
             &tx, &engine, MODULE_CONST(Database, MagnetarTxMode, READ_ONLY)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarTable, Tag, Attach)(
             &tags, &tx, Tag_Schema()) == STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarTable, Tag, Count)(&tags, &tx, &count) ==
         STATUS_CONST(SUCCESS));
  assert(count == 20U);

  {
    TTag out = {0};
    char lbl[32] = "tag-0195";
    assert(MODULE_FUNC(Database, MagnetarTable, Tag, GetByUnique)(
               &tags, &tx, MAGNETAR_FIELD(Tag, label), lbl, &out) ==
           STATUS_CONST(SUCCESS));
    assert(out.id == 195U);
  }

  assert(MODULE_FUNC(Database, MagnetarTransaction, Commit)(&tx) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarEngine, Close)(&engine) ==
         STATUS_CONST(SUCCESS));
  assert(allocCtx.activeAllocs == 0U);
  assert(allocCtx.activeBytes == 0U);
  CleanupFiles();
}

static void TestTransparentBlobCompression(void) {
  TrackingAllocContext allocCtx = {0};
  MODULE_TYPE(Database, MagnetarPagerOptions) opts =
      MODULE_FUNC(Database, MagnetarEngine, DefaultOptions)();
  MODULE_TYPE(Database, MagnetarEngine) engine = {0};
  MODULE_TYPE(Database, MagnetarTransaction) tx = {0};
  MODULE_TYPE(Database, MagnetarPagerStats) stats = {0};
  MODULE_TYPE(Database, MagnetarTextRef) compRef = {0};
  MODULE_TYPE(Database, MagnetarBlobRef) rawRef = {0};
  char bigText[12001];
  char readText[12001];
  unsigned char noisy[512];
  unsigned char readNoisy[512];
  size_t outLen = 0U;

  CleanupFiles();
  opts.allocator = MakeTrackingAllocator(&allocCtx);

  for (size_t i = 0U; i < 12000U; ++i) {
    bigText[i] = (char)('A' + (i % 4U));
  }
  bigText[12000] = '\0';

  for (size_t i = 0U; i < sizeof(noisy); ++i) {
    noisy[i] = (unsigned char)((i * 73U + (i >> 2U) * 19U) ^ 0xA5U);
  }

  assert(MODULE_FUNC(Database, MagnetarEngine, Open)(&engine, kMainDbPath,
                                                     &opts) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarTransaction, Begin)(
             &tx, &engine, MODULE_CONST(Database, MagnetarTxMode, READ_WRITE)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarTransaction, WriteText)(
             &tx, bigText, &compRef) == STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarTransaction, WriteBlob)(
             &tx, noisy, sizeof(noisy), &rawRef) == STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarTransaction, Commit)(&tx) ==
         STATUS_CONST(SUCCESS));

  /* 12000 bytes uncompressed = 3 pages; compressed should fit in 1 page! */
  assert(MODULE_FUNC(Database, MagnetarEngine, Stats)(&engine, &stats) ==
         STATUS_CONST(SUCCESS));
  assert(stats.totalPages <= 4U);

  assert(MODULE_FUNC(Database, MagnetarTransaction, Begin)(
             &tx, &engine, MODULE_CONST(Database, MagnetarTxMode, READ_ONLY)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarTransaction, ReadText)(
             &tx, compRef, readText, sizeof(readText), &outLen) ==
         STATUS_CONST(SUCCESS));
  assert(outLen == 12000U);
  assert(strcmp(readText, bigText) == 0);

  assert(MODULE_FUNC(Database, MagnetarTransaction, ReadBlob)(
             &tx, rawRef, readNoisy, sizeof(readNoisy), &outLen) ==
         STATUS_CONST(SUCCESS));
  assert(outLen == sizeof(noisy));
  assert(memcmp(readNoisy, noisy, sizeof(noisy)) == 0);

  assert(MODULE_FUNC(Database, MagnetarTransaction, Commit)(&tx) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarEngine, Close)(&engine) ==
         STATUS_CONST(SUCCESS));

  assert(allocCtx.activeAllocs == 0U);
  assert(allocCtx.activeBytes == 0U);
  CleanupFiles();
}

static void TestFileLocking(void) {
  MODULE_TYPE(Database, MagnetarPagerOptions) opts =
      MODULE_FUNC(Database, MagnetarEngine, DefaultOptions)();
  MODULE_TYPE(Database, MagnetarEngine) e1 = {0};
  MODULE_TYPE(Database, MagnetarEngine) e2 = {0};
  OPSTATUS st;

  CleanupFiles();
  assert(MODULE_FUNC(Database, MagnetarEngine, Open)(&e1, kMainDbPath, &opts) ==
         STATUS_CONST(SUCCESS));

  /* Second open without NO_LOCK: if OS/flock enforces per-FD locks, must fail
     with WOULD_BLOCK; if NO_LOCK is passed, must always succeed. */
  st = MODULE_FUNC(Database, MagnetarEngine, Open)(&e2, kMainDbPath, &opts);
  if (st != STATUS_CONST(SUCCESS)) {
    assert(st == STATUS_CONST(WOULD_BLOCK) || st == STATUS_CONST(BUSY));
  } else {
    assert(MODULE_FUNC(Database, MagnetarEngine, Close)(&e2) ==
           STATUS_CONST(SUCCESS));
  }

  opts.openFlags |=
      (uint32_t)MODULE_CONST(Database, MagnetarOpenFlag, NO_LOCK);
  assert(MODULE_FUNC(Database, MagnetarEngine, Open)(&e2, kMainDbPath, &opts) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarEngine, Close)(&e2) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarEngine, Close)(&e1) ==
         STATUS_CONST(SUCCESS));

  CleanupFiles();
}

int main(void) {
  InitTestPaths();
  TestModelListDropVerifyAndBackup();
  TestCompactTo();
  TestTransparentBlobCompression();
  TestFileLocking();
  CleanupTestRoot();
  printf("MagnetarProduction tests passed!\n");
  return 0;
}
