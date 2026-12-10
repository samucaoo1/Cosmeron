#include "../../Cosmeron/Modules/Database/Database.h"
#include "../../Cosmeron/Modules/Database/Magnetar/Table.def"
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

typedef struct UserRecord {
  uint64_t id;
  char name[64];
  char email[128];
  uint32_t age;
  MODULE_TYPE(Database, MagnetarTextRef) bio;
} UserRecord;

enum {
  USER_FIELD_ID = 0,
  USER_FIELD_NAME = 1,
  USER_FIELD_EMAIL = 2,
  USER_FIELD_AGE = 3,
  USER_FIELD_BIO = 4
};

TEMPLATE_Database_MagnetarTable(User, UserRecord, uint64_t);

static const MODULE_TYPE(Database, MagnetarFieldDesc) kUserFields[] = {
    {"id", (uint16_t)MODULE_CONST(Database, MagnetarFieldType, U64),
     (uint16_t)MODULE_CONST(Database, MagnetarFieldFlag, KEY) |
         (uint16_t)MODULE_CONST(Database, MagnetarFieldFlag, AUTO_ID),
     (uint32_t)offsetof(UserRecord, id), (uint32_t)sizeof(uint64_t)},
    {"name", (uint16_t)MODULE_CONST(Database, MagnetarFieldType, FIXED_TEXT),
     (uint16_t)MODULE_CONST(Database, MagnetarFieldFlag, INDEX),
     (uint32_t)offsetof(UserRecord, name), 64U},
    {"email", (uint16_t)MODULE_CONST(Database, MagnetarFieldType, FIXED_TEXT),
     (uint16_t)MODULE_CONST(Database, MagnetarFieldFlag, UNIQUE),
     (uint32_t)offsetof(UserRecord, email), 128U},
    {"age", (uint16_t)MODULE_CONST(Database, MagnetarFieldType, U32),
     (uint16_t)MODULE_CONST(Database, MagnetarFieldFlag, INDEX),
     (uint32_t)offsetof(UserRecord, age), (uint32_t)sizeof(uint32_t)},
    {"bio", (uint16_t)MODULE_CONST(Database, MagnetarFieldType, TEXT_REF),
     (uint16_t)MODULE_CONST(Database, MagnetarFieldFlag, PLAIN),
     (uint32_t)offsetof(UserRecord, bio),
     (uint32_t)sizeof(MODULE_TYPE(Database, MagnetarTextRef))},
};

static const MODULE_TYPE(Database, MagnetarSchemaDesc) kUserSchema = {
    "Users", 1U, (uint32_t)sizeof(UserRecord), kUserFields, 5U};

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
  snprintf(leaf, sizeof(leaf), "cosmeron_magnetar_table_%lu", pid);
  assert(MODULE_CALL(File, Path, Join,
                     (tmpDir, leaf, gTestRoot, sizeof(gTestRoot), &req)) ==
         STATUS_CONST(SUCCESS));
  (void)MODULE_CALL(File, Directory, RemoveAll, (gTestRoot));
  assert(MODULE_CALL(File, Directory, CreateAll, (gTestRoot)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(File, Path, Join,
                     (gTestRoot, "table_test.mgtr", kTestDbPath,
                      sizeof(kTestDbPath), &req)) == STATUS_CONST(SUCCESS));
}

static void CleanupTestRoot(void) {
  (void)MODULE_CALL(File, Directory, RemoveAll, (gTestRoot));
}

static void CleanupTestFile(void) { (void)remove(kTestDbPath); }

static void TestFullTableLifecycle(void) {
  TrackingAllocContext allocCtx = {0};
  MODULE_TYPE(Database, MagnetarPagerOptions) opts =
      MODULE_FUNC(Database, MagnetarEngine, DefaultOptions)();
  MODULE_TYPE(Database, MagnetarEngine) engine = {0};
  MODULE_TYPE(Database, MagnetarTransaction) tx = {0};
  MODULE_TYPED(Database, MagnetarTable, User) users = {0};
  UserRecord u1 = {0};
  UserRecord u2 = {0};
  UserRecord u3 = {0};
  UserRecord out = {0};
  uint64_t count = 0U;
  bool exists = false;
  char bioBuf[128];

  CleanupTestFile();
  opts.allocator = MakeTrackingAllocator(&allocCtx);

  assert(MODULE_FUNC(Database, MagnetarEngine, Open)(&engine, kTestDbPath,
                                                     &opts) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarTransaction, Begin)(
             &tx, &engine, MODULE_CONST(Database, MagnetarTxMode, READ_WRITE)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarTable, User, Attach)(&users, &tx,
                                                            &kUserSchema) ==
         STATUS_CONST(SUCCESS));

  snprintf(u1.name, sizeof(u1.name), "Alice");
  snprintf(u1.email, sizeof(u1.email), "alice@cosmeron.dev");
  u1.age = 29U;
  assert(MODULE_FUNC(Database, MagnetarTransaction, WriteText)(
             &tx, "Systems engineer in C11", &u1.bio) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarTable, User, Insert)(&users, &tx, &u1) ==
         STATUS_CONST(SUCCESS));
  assert(u1.id == 1U);

  snprintf(u2.name, sizeof(u2.name), "Bob");
  snprintf(u2.email, sizeof(u2.email), "bob@cosmeron.dev");
  u2.age = 35U;
  assert(MODULE_FUNC(Database, MagnetarTable, User, Insert)(&users, &tx, &u2) ==
         STATUS_CONST(SUCCESS));
  assert(u2.id == 2U);

  snprintf(u3.name, sizeof(u3.name), "Carol");
  snprintf(u3.email, sizeof(u3.email), "carol@cosmeron.dev");
  u3.age = 29U;
  assert(MODULE_FUNC(Database, MagnetarTable, User, Insert)(&users, &tx, &u3) ==
         STATUS_CONST(SUCCESS));
  assert(u3.id == 3U);

  /* UNIQUE constraint violation on Insert */
  {
    UserRecord dupEmail = {0};
    snprintf(dupEmail.name, sizeof(dupEmail.name), "FakeAlice");
    snprintf(dupEmail.email, sizeof(dupEmail.email), "alice@cosmeron.dev");
    dupEmail.age = 40U;
    assert(MODULE_FUNC(Database, MagnetarTable, User, Insert)(
               &users, &tx, &dupEmail) == STATUS_CONST(ALREADY_EXISTS));
  }

  assert(MODULE_FUNC(Database, MagnetarTransaction, Commit)(&tx) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarEngine, Close)(&engine) ==
         STATUS_CONST(SUCCESS));

  /* Reopen in READ_ONLY and verify persistence + GetByUnique */
  opts.openFlags =
      (uint32_t)MODULE_CONST(Database, MagnetarOpenFlag, READ_ONLY);
  assert(MODULE_FUNC(Database, MagnetarEngine, Open)(&engine, kTestDbPath,
                                                     &opts) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarTransaction, Begin)(
             &tx, &engine, MODULE_CONST(Database, MagnetarTxMode, READ_ONLY)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarTable, User, Attach)(&users, &tx,
                                                            &kUserSchema) ==
         STATUS_CONST(SUCCESS));

  assert(MODULE_FUNC(Database, MagnetarTable, User, Count)(&users, &tx,
                                                           &count) ==
         STATUS_CONST(SUCCESS));
  assert(count == 3U);

  assert(MODULE_FUNC(Database, MagnetarTable, User, Exists)(&users, &tx, 2U,
                                                            &exists) ==
         STATUS_CONST(SUCCESS));
  assert(exists);

  assert(MODULE_FUNC(Database, MagnetarTable, User, Get)(&users, &tx, 1U,
                                                         &out) ==
         STATUS_CONST(SUCCESS));
  assert(out.id == 1U && strcmp(out.name, "Alice") == 0 && out.age == 29U);
  assert(MODULE_FUNC(Database, MagnetarTransaction, ReadText)(
             &tx, out.bio, bioBuf, sizeof(bioBuf), NULL) ==
         STATUS_CONST(SUCCESS));
  assert(strcmp(bioBuf, "Systems engineer in C11") == 0);

  {
    char lookupEmail[128] = "bob@cosmeron.dev";
    memset(&out, 0, sizeof(out));
    assert(MODULE_FUNC(Database, MagnetarTable, User, GetByUnique)(
               &users, &tx, USER_FIELD_EMAIL, lookupEmail, &out) ==
           STATUS_CONST(SUCCESS));
    assert(out.id == 2U && strcmp(out.name, "Bob") == 0);
  }

  /* Write operations must be rejected in READ_ONLY tx */
  assert(MODULE_FUNC(Database, MagnetarTable, User, Remove)(&users, &tx, 1U) ==
         STATUS_CONST(INVALID_ARGUMENT));
  assert(MODULE_FUNC(Database, MagnetarTransaction, Commit)(&tx) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarEngine, Close)(&engine) ==
         STATUS_CONST(SUCCESS));

  /* Reopen READ_WRITE: test Update, Upsert, Remove, Rollback */
  opts.openFlags =
      (uint32_t)MODULE_CONST(Database, MagnetarOpenFlag, READ_WRITE);
  assert(MODULE_FUNC(Database, MagnetarEngine, Open)(&engine, kTestDbPath,
                                                     &opts) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarTransaction, Begin)(
             &tx, &engine, MODULE_CONST(Database, MagnetarTxMode, READ_WRITE)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarTable, User, Attach)(&users, &tx,
                                                            &kUserSchema) ==
         STATUS_CONST(SUCCESS));

  /* Update Bob's email to collide with Carol -> must fail atomically */
  snprintf(u2.email, sizeof(u2.email), "carol@cosmeron.dev");
  assert(MODULE_FUNC(Database, MagnetarTable, User, Update)(&users, &tx,
                                                            &u2) ==
         STATUS_CONST(ALREADY_EXISTS));

  /* Update Bob's email to a new unique email */
  snprintf(u2.email, sizeof(u2.email), "robert@cosmeron.dev");
  u2.age = 36U;
  assert(MODULE_FUNC(Database, MagnetarTable, User, Update)(&users, &tx,
                                                            &u2) ==
         STATUS_CONST(SUCCESS));
  {
    char oldEmail[128] = "bob@cosmeron.dev";
    char newEmail[128] = "robert@cosmeron.dev";
    assert(MODULE_FUNC(Database, MagnetarTable, User, GetByUnique)(
               &users, &tx, USER_FIELD_EMAIL, oldEmail, &out) ==
           STATUS_CONST(NOT_FOUND));
    assert(MODULE_FUNC(Database, MagnetarTable, User, GetByUnique)(
               &users, &tx, USER_FIELD_EMAIL, newEmail, &out) ==
           STATUS_CONST(SUCCESS));
    assert(out.id == 2U && out.age == 36U);
  }

  /* Upsert existing (id=3) and new (id=0 -> auto-id 4) */
  u3.age = 30U;
  assert(MODULE_FUNC(Database, MagnetarTable, User, Upsert)(&users, &tx, &u3) ==
         STATUS_CONST(SUCCESS));
  {
    UserRecord u4 = {0};
    snprintf(u4.name, sizeof(u4.name), "Dave");
    snprintf(u4.email, sizeof(u4.email), "dave@cosmeron.dev");
    u4.age = 41U;
    assert(MODULE_FUNC(Database, MagnetarTable, User, Upsert)(&users, &tx,
                                                              &u4) ==
           STATUS_CONST(SUCCESS));
    assert(u4.id == 4U);
  }

  /* Remove Alice (id=1) */
  assert(MODULE_FUNC(Database, MagnetarTable, User, Remove)(&users, &tx, 1U) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarTable, User, Count)(&users, &tx,
                                                           &count) ==
         STATUS_CONST(SUCCESS));
  assert(count == 3U);

  assert(MODULE_FUNC(Database, MagnetarTransaction, Commit)(&tx) ==
         STATUS_CONST(SUCCESS));

  /* Rollback test: remove Bob, then rollback -> Bob & count=3 preserved */
  assert(MODULE_FUNC(Database, MagnetarTransaction, Begin)(
             &tx, &engine, MODULE_CONST(Database, MagnetarTxMode, READ_WRITE)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarTable, User, Remove)(&users, &tx, 2U) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarTransaction, Rollback)(&tx) ==
         STATUS_CONST(SUCCESS));

  assert(MODULE_FUNC(Database, MagnetarTransaction, Begin)(
             &tx, &engine, MODULE_CONST(Database, MagnetarTxMode, READ_ONLY)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarTable, User, Count)(&users, &tx,
                                                           &count) ==
         STATUS_CONST(SUCCESS));
  assert(count == 3U);
  assert(MODULE_FUNC(Database, MagnetarTable, User, Get)(&users, &tx, 2U,
                                                         &out) ==
         STATUS_CONST(SUCCESS));
  assert(strcmp(out.email, "robert@cosmeron.dev") == 0);

  /* Schema version mismatch check */
  {
    MODULE_TYPE(Database, MagnetarSchemaDesc) v2 = kUserSchema;
    v2.version = 2U;
    assert(MODULE_FUNC(Database, MagnetarTable, User, Attach)(&users, &tx,
                                                              &v2) ==
           STATUS_CONST(INVALID_SEQUENCE));
  }

  assert(MODULE_FUNC(Database, MagnetarTransaction, Commit)(&tx) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_FUNC(Database, MagnetarEngine, Close)(&engine) ==
         STATUS_CONST(SUCCESS));

  assert(allocCtx.activeAllocs == 0U);
  assert(allocCtx.activeBytes == 0U);
  CleanupTestFile();
}

int main(void) {
  InitTestPaths();
  TestFullTableLifecycle();
  CleanupTestRoot();
  printf("MagnetarTable tests passed!\n");
  return 0;
}
